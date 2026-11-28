using System.Collections.Generic;
using UnityEngine;

namespace Dream
{
    // "Seguir soñando": un camino de nubes que sale por la puerta del cuarto y no termina nunca. Parkour facil:
    // nubes anchas casi siempre pegadas, de vez en cuando un hueco corto que se salta trotando, escalones bajos y una
    // curva suave que sube despacio hacia la luna. Va creando nubes delante del jugador y recicla las de atras.
    // Si cae, el cuarto lo recibe de nuevo (PlayerRig.Respawn) y el camino vuelve a nacer en la puerta.
    public class CloudPath : MonoBehaviour
    {
        [Tooltip("Donde empieza el camino (el umbral de la puerta); su forward es la direccion inicial")] public Transform start;
        public Mesh[] cloudMeshes;
        public Material cloudMaterial;
        public int alive = 24, behind = 4;
        public float minWidth = 3.5f, maxWidth = 4.5f, minLength = 4f, maxLength = 6f;
        [Tooltip("Hueco entre nubes cada 3-4 (el salto trotando llega a ~1.4 m)")] public float minGap = 0.4f, maxGap = 0.9f;
        [Tooltip("Cuanto mas abajo de la ultima nube pisada cuenta como caida")] public float fallDepth = 12f;
        public int seed = 333;

        class Platform { public Transform t; public float y; }

        readonly List<Platform> _live = new List<Platform>();
        readonly Queue<Transform> _pool = new Queue<Transform>();
        System.Random _rng;
        Vector3 _cursor; float _yaw, _turn; int _sinceGap, _nextGap, _made;
        float _lastGroundY; bool _falling;

        public int Count => _live.Count;
        public int Made => _made;

        void OnEnable() => Restart();

        public void Restart()
        {
            foreach (var p in _live) { p.t.gameObject.SetActive(false); _pool.Enqueue(p.t); }
            _live.Clear();
            _rng = new System.Random(seed);
            var s = start ? start : transform;
            _cursor = s.position; _yaw = s.eulerAngles.y; _turn = 0f;
            _sinceGap = 0; _nextGap = 4; _made = 0; _falling = false;
            _lastGroundY = _cursor.y;
            for (int i = 0; i < alive; i++) Spawn();
        }

        float R(float a, float b) => Mathf.Lerp(a, b, (float)_rng.NextDouble());

        void Spawn()
        {
            float w = R(minWidth, maxWidth), len = R(minLength, maxLength);
            // las primeras tres van pegadas y planas: el jugador sale por la puerta sin sorpresas
            bool gap = _made > 3 && ++_sinceGap >= _nextGap;
            float g = gap ? R(minGap, maxGap) : -0.35f;               // sin hueco, se montan un poco una sobre otra
            if (gap) { _sinceGap = 0; _nextGap = 3 + _rng.Next(2); }
            float dy = _made < 3 ? 0f : gap ? R(-0.1f, 0.25f) : R(-0.15f, 0.3f);
            // curva suave: el giro cambia de a poco y vuelve solo hacia el rumbo inicial
            _turn = Mathf.Clamp(_turn * 0.8f + R(-6f, 6f), -9f, 9f);
            if (_made >= 3) _yaw += _turn;
            var dir = Quaternion.Euler(0f, _yaw, 0f) * Vector3.forward;
            var top = _cursor + dir * (g + len * 0.5f) + Vector3.up * dy;

            var t = _pool.Count > 0 ? _pool.Dequeue() : Create();
            t.SetPositionAndRotation(top, Quaternion.Euler(0f, _yaw, 0f));
            var box = t.GetComponent<BoxCollider>();
            box.size = new Vector3(w + 0.3f, 1f, len + 0.3f);         // apenas mas ancha que lo que se ve: perdona el borde
            box.center = new Vector3(0f, -0.5f, 0f);
            Dress(t, w, len);
            t.gameObject.SetActive(true);
            _live.Add(new Platform { t = t, y = top.y });
            _cursor = top + dir * (len * 0.5f);
            _made++;
        }

        Transform Create()
        {
            var go = new GameObject("Nube_Camino");
            go.transform.SetParent(transform, false);
            go.AddComponent<BoxCollider>();
            go.AddComponent<SurfaceTag>().type = SurfaceType.Cloud;
            for (int k = 0; k < 3; k++)
            {
                var v = new GameObject("Algodon_" + k);
                v.transform.SetParent(go.transform, false);
                v.AddComponent<MeshFilter>();
                var mr = v.AddComponent<MeshRenderer>();
                mr.sharedMaterial = cloudMaterial;
                mr.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            }
            return go.transform;
        }

        // el algodon: una nube aplanada que cubre la plataforma y dos bultos en los bordes; la parte de arriba queda
        // un poco por encima de la colision para que los pies se hundan apenas
        void Dress(Transform t, float w, float len)
        {
            if (cloudMeshes == null || cloudMeshes.Length == 0) return;
            for (int k = 0; k < t.childCount; k++)
            {
                var v = t.GetChild(k);
                var mesh = cloudMeshes[_rng.Next(cloudMeshes.Length)];
                v.GetComponent<MeshFilter>().sharedMesh = mesh;
                var b = mesh.bounds;
                float sx, sz, sy, x, z, topY;
                if (k == 0) { sx = w * 1.08f; sz = len * 1.08f; sy = 1.3f; x = 0f; z = 0f; topY = 0.06f; }
                else
                {
                    sx = R(1.4f, 2.2f); sz = R(1.6f, 2.6f); sy = R(0.7f, 1.1f);
                    x = (k == 1 ? -1f : 1f) * w * R(0.42f, 0.52f); z = R(-0.3f, 0.3f) * len; topY = R(0.15f, 0.4f);
                }
                var scale = new Vector3(sx / Mathf.Max(0.01f, b.size.x), sy / Mathf.Max(0.01f, b.size.y), sz / Mathf.Max(0.01f, b.size.z));
                v.localScale = scale;
                v.localRotation = Quaternion.identity;
                v.localPosition = new Vector3(x - b.center.x * scale.x, topY - b.max.y * scale.y, z - b.center.z * scale.z);
            }
        }

        void Update()
        {
            var rig = PlayerRig.Instance;
            if (rig == null || _live.Count == 0) return;
            var p = rig.transform.position;

            // en que nube esta (la mas cercana en planta)
            int near = 0; float best = float.MaxValue;
            for (int i = 0; i < _live.Count; i++)
            {
                var d = _live[i].t.position - p; d.y = 0f;
                if (d.sqrMagnitude < best) { best = d.sqrMagnitude; near = i; }
            }
            if (best < 9f && p.y > _live[near].y - 1.5f) _lastGroundY = _live[near].y;

            // recicla las de atras y crea delante
            while (near > behind)
            {
                var old = _live[0];
                old.t.gameObject.SetActive(false); _pool.Enqueue(old.t); _live.RemoveAt(0); near--;
                Spawn();
            }

            // cayo: vuelve al cuarto y el camino nace otra vez en la puerta
            if (!_falling && p.y < _lastGroundY - fallDepth && (GameFlow.Instance == null || GameFlow.Instance.State == GameState.Playing))
                StartCoroutine(Fall(rig));
        }

        System.Collections.IEnumerator Fall(PlayerRig rig)
        {
            _falling = true;
            rig.Respawn();
            yield return new WaitForSeconds(0.8f);                       // ya con la pantalla en blanco
            Restart();
        }
    }
}

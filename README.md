# Sueño Lúcido — Taller Final (Electiva IV, UPTC)

Proyecto de **Camilo Antonio Merchan Santos — 202220095**. Un viaje en primera persona por ocho sueños, entre el
amanecer y la medianoche. Unity **6000.6.9f1** con **HDRP 17.6**.

Esta rama contiene solo el Taller Final:

| Carpeta | Contenido |
|---|---|
| `TallerFinal/` | El proyecto de Unity (abrir esta carpeta en Unity Hub) |
| `TallerFinal/Docs/` | Guía de entrega, créditos, rúbrica y diagrama del Animator |
| `tools/taller_final/` | Scripts de Python/Blender que generan texturas, cielos, modelos y animaciones |
| `SourceArt/TallerFinal/` | Arte fuente de Blender y capturas de evidencia |
| `Taller Final.pdf` | Enunciado del taller |

## Clonar y abrir

```powershell
git clone --branch taller-final --single-branch https://github.com/camilin69/proyectos-unity.git
```

1. En **Unity Hub**: **Add > Add project from disk** y elegir `proyectos-unity/TallerFinal`.
2. Abrir con **Unity 6000.6.9f1**. La primera importación tarda varios minutos (Unity regenera `Library`).
3. Abrir `Assets/_Project/Scenes/Boot.unity` y pulsar **Play**.

La música es comercial y no se versiona (`Assets/_Project/Audio/Music/`); el juego funciona sin ella. El
ejecutable de la entrega sí la incluye.

## Jugar el ejecutable

Descomprimir el zip de la entrega y abrir `SuenoLucido.exe` (Windows 10/11 de 64 bits).
Controles, los ocho sueños y cómo está hecho: [`TallerFinal/Docs/README_ENTREGA.md`](TallerFinal/Docs/README_ENTREGA.md).

## Generar el ejecutable

**File > Build Profiles > Windows > Build**, a una carpeta `TallerFinal/Build`. Para compartirlo, comprimir todo
menos la carpeta `*_BackUpThisFolder_ButDontShipItWithYourGame`.

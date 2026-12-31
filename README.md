# OzRo Client

Parche de cliente de Ragnarok Online para **OzRagnarok** (3 jugadores). Se mantiene a mano, sin updater. Se edita `patch/` y al pushear a `master` un Action publica `patch.zip` en un release rodante; cada jugador lo descomprime en la raíz de su cliente. Sitio informativo: `https://ro.ozkr.net/`.

## Docs

- `docs/decisiones.md` — por qué el cliente está armado así y qué cuidar al cambiarlo.
- `docs/client-assets.md` — carpetas, tipos de archivo y cableado (mapas/alias, items, mobs/NPCs identity+jobname, ACT→wav, inventario).
- `docs/ragexe-internals.md` — parches del `OzRo.exe`.
- Cutins de diálogo (Genkit → `patch/data/` → NPC): `../rathena/docs/ozro-design/20-npc-cutins.md`.

## Estructura

```
patch/
  OzRo.exe
  data.ini
  gefenia.grf       mapas custom
  System/           Lua de items, quests y Towninfo
  data/             todos los assets custom, sueltos
  OzRo.ico, Setup.exe, mfc100.dll
dist/patch.zip      (local; el Action publica el zip en Releases)
tools/grf.py        lector/extractor GRF v2
tools/grf_pack.py   empaquetador GRF v2
tools/loose_data.py   traduce rutas coreanas al nombre en disco
tmp/                pruebas y GRFs locales (ignorado por git)
```

`patch/data/` y `patch/System/` son la fuente canónica. Para probar, copiá el contenido de `patch/` a la carpeta del cliente: `OzRo.exe` lee `data/` antes que cualquier GRF. Los jugadores reciben esos mismos archivos sueltos en `patch.zip`. Si borrás un archivo de `patch/`, hay que borrarlo a mano en las carpetas de los clientes.

El `.exe` solo se toca en casos extremos.

### Nombres coreanos

El cliente abre los archivos sueltos con la codificación occidental (Windows-1252), así que las carpetas y archivos coreanos se guardan en su forma "mojibake". Para traducir una ruta:

```bash
python3 tools/loose_data.py "data/texture/유저인터페이스/item/foo.bmp"
```

| Coreano | En disco |
|---|---|
| `유저인터페이스` | `À¯ÀúÀÎÅÍÆäÀÌ½º` |
| `아이템` | `¾ÆÀÌÅÛ` |
| `몬스터` | `¸ó½ºÅÍ` |
| `악세사리` | `¾Ç¼¼»ç¸®` |
| `인간족` | `ÀÎ°£Á·` |
| `남` | `³²` |
| `여` | `¿©` |
| `몸` | `¸ö` |
| `머리` | `¸Ó¸®` |

Un nombre en coreano real dentro de `patch/` no lo encuentra el cliente. Para editar un archivo de `data.grf`, extraelo con `tools/grf.py` y guardalo en la ruta traducida.

## Items

- Editar `patch/System/itemInfo_EN.lua` dentro de `tbl`.
- Encoding mixto: texto visible en **ISO-8859-1/CP1252**; `ResourceName` vanilla en **CP949**; custom en ASCII (`ozro_*`).
- Abrir y guardar el archivo como **ISO-8859-1 estricto** (no UTF-8 ni autodetectado). Los `ResourceName` coreanos se ven como mojibake y no se tocan. Revisar con `git diff` que solo cambiaron las líneas editadas.
- Para añadir o corregir un item: editar `patch/System/itemInfo_EN.lua` y poner los BMP en `patch/data/texture/À¯ÀúÀÎÅÍÆäÀÌ½º/item|collection/<resource>.bmp`; alta en `rathena/db/import/item_db.yml` (fuera de este repo), probar con `@reloaditemdb` y `@item`.
- Si el `ResourceName` es custom y falta el BMP de item o collection, el cliente muestra `Resource File Loading fail`.

## Quests y CTRL+U

- El server define las quests en `rathena/db/import/quest_db.yml` y en los scripts (`setquest`/`setquestinfo`).
- El cliente muestra la ventana CTRL+U desde `patch/System/OngoingQuestInfoList_True_EN.lub` (y variantes `_EN`/`_True`). **Cada QuestID debe existir en ambos lados**: si falta en el cliente, la quest aparece vacía/rota aunque el server la tenga.
- Bounty boards: `F_Bounty_Board` recibe cuartetos `MonsterID, QuestID, BaseExp, JobExp`; cada `QuestID` tiene que estar en `quest_db.yml` y en la lista del cliente.
- Estado actual: los 290 IDs custom de `quest_db.yml` (incluidas las bounty boards) están presentes en la lista del cliente.
- `npc/custom/ozro/hunting_missions.txt` (Hunting Missions, Euphy) está deshabilitado en `scripts_custom.conf`. Usa variables de personaje (`Mission0`, `#Mission_Delay`), **no** el sistema de quests, así que no afecta CTRL+U.
- En `npc/custom/ozro/bounty/Geffen.txt` están comentados `FAKE_ANGEL` (1371/62691) y `MINI_DEMON` (1292/62693). Ambos IDs existen hoy en `quest_db.yml` y en la lista del cliente; se pueden reactivar y probar.
- Al crear una quest custom: alta en `quest_db.yml`, entrada en la lista del cliente, y prueba en CTRL+U. `DISABLE_QUESTINFO_MARKERS` solo oculta el icono de questinfo sobre el NPC, no la ventana de quests.

## Mapas sin árboles de navidad

El `data.grf` actual trae versiones de evento en varias ciudades. Los overrides no-event viven en `patch/data/`:

| Mapa | `.rsw` (modelos) | `.gnd` (piso/sombras) |
|---|---|---|
| `prontera` | `pprontera.rsw` del mismo `data.grf` | `pprontera.gnd` |
| `geffen`, `izlude`, `aldebaran`, `alberta`, `hugel` | `Ragnarok_210607/data.grf` | el `.gnd` de la misma fuente |

- El `.rsw` quita árboles y decoración; el `.gnd` aporta las texturas de piso y los lightmaps con las sombras horneadas. Si se cambia solo el `.rsw`, quedan las sombras del mapa de evento (árboles que ya no están).
- No se reemplaza el `.gat`: la colisión y el `map_cache` del server no cambian.
- Los `.rsw` de las 5 ciudades coinciden byte a byte con `Ragnarok_210607/data.grf`, así que su `.gnd` es el par correcto.
- Para revertir un mapa: borrar sus archivos de `patch/data/`.
- Izlude conserva 4 modelos pequeños de pan navideño, no árboles; el resto de las ciudades quedó sin referencias navideñas.
- Otras ciudades: Rachel/Malangdo/Lasagna tienen referencias menores; Payon, Lighthalzen, Einbroch, Veins, Umbala, etc. tienen el RSW cifrado y no se escanearon.
- Si el cliente muestra modelos faltantes o NPCs desalineados, probar el set GND/RSW completo de la misma fuente o revertir ese mapa puntual.

## Imágenes (genkit, externo)

Herramienta: `/home/oz/Code/genkit` (perfiles YAML + Replicate/RunPod). Perfiles RO:

- `ro-item-icon`: RD+ `skill_icon`, genera 96×96 y deja BMP **24×24, 8bpp, fondo magenta**.
- `ro-item-illustration`: RunPod Flux Schnell, genera 512×688 y deja BMP **75×100, 24bpp, fondo blanco**.

Flujo recomendado: **3 variantes de icono y 3 de ilustración por item, con seed random**, armar una overview y que el usuario elija. No elegir automáticamente.

```bash
cd /home/oz/Code/genkit
./run.sh image --profile ro-item-icon --prompt "..." --out /ruta/item/<resource>.bmp
./run.sh image --profile ro-item-illustration --prompt "..." --out /ruta/collection/<resource>.bmp
```

Preferencias de estilo:

- Iconos: pixel art RO, silueta clara, 1px de outline, sin texto.
- Ilustraciones: acuarela/lápiz de color, ligera inclinación en tres cuartos, sombra suave separada del objeto, fondo blanco.
- Los perfiles hacen el postproceso local con Pillow; `--out` debe terminar en `.bmp`.

## Sprites (recolor sin IA)

`tools/spr_decode.py` / `tools/spr_encode.py`: decompilar un `.spr` a `tmp/spr_work/…` (PNG indexados + `spr.json` + paleta), editar en GIMP, recompilar a un `.spr` **nuevo** con validación de paleta/transparencia/tamaños. El `.act` donante se copia con `--copy-act`. No toca GRFs; el empaque (overwrite/append) es aparte. Detalle: `docs/client-assets.md`.

## GRF

`tools/grf.py` lee GRF v2, lista y extrae. `tools/grf_pack.py` empaqueta GRF v2 y normaliza cada componente de ruta a CP949.

```bash
python3 tools/grf.py info tmp/rdata.grf
python3 tools/grf.py list tmp/rdata.grf --filter collection --limit 20
python3 tools/grf.py extract tmp/rdata.grf "data/texture/.../collection/amber.bmp" --out /tmp/amber.bmp
python3 tools/grf.py extract-matching tmp/rdata.grf --filter .gat --out-dir /tmp/gat --limit 3
```

Los mapas `.gat`/`.rsw`/`.gnd` de rdata son plaintext. La única entrada DES se reporta como no soportada.

## Assets web (ozro-site)

Todo el build de assets del sitio vive aquí (ozro-site no tiene generadores):

```bash
# Sprites items/mobs/NPCs (+ manifest + alias-map)
python3 tools/build_web_atlases.py --out tmp/web-assets
# luego copiar tmp/web-assets/{items,mobs,npcs,manifest.json,alias-map.json}
#   → ../ozro-site/assets/

# Cartas
python3 tools/build_card_book.py --out ../ozro-site/assets/cards

# Mapas / farming / transport
python3 tools/build_map_images.py --out ../ozro-site/assets/maps
python3 tools/build_farming_data.py
node tools/build_transport_map.mjs   # requiere deps de ozro-site (@linemap/core)
```

Overrides PNG para modelos `.gr2`: `data/overrides/mobs/`.

## Enviar cambios

1. Editar los archivos en `patch/data/` o `patch/System/` y probar.
2. Pushear a `master`. El Action `Release patch` comprime `patch/` y publica un release rodante con tag `patch` (un solo zip, se sobrescribe).
3. Link estable: `https://github.com/ozkar-co/ozro-cli/releases/latest/download/patch.zip` — descomprimir en la raíz del cliente.
4. Para forzar una publicación sin tocar `patch/`: Actions → Release patch → Run workflow.

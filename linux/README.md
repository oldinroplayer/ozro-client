# Lanzador Linux

Código del lanzador de OzRo en Linux. En `patch/` solo va el binario compilado.

POSIX: el ejecutable no lleva extensión. El archivo que viaja a los jugadores es `patch/OzRo`.

## Compilar

```bash
make -C linux
```

Deja `patch/OzRo`. Hace falta `gcc` y `make`. El zip del patch sale de `patch/`, así que hay que recompilar y dejar el binario ahí antes de publicar.

## Qué hace

`OzRo` busca su propia carpeta, que es la raíz del cliente. Si falta el prefix de Wine, corre `./setup.sh`. Después lanza `wine OzRo.exe` desacoplado y termina: la consola no queda abierta y el doble clic no abre un editor.

La salida de Wine queda en `~/.local/share/ozro/ozro.log`, o en `$XDG_DATA_HOME/ozro/ozro.log`. El prefix por defecto es `~/.local/share/ozro/wine`. Se puede cambiar con `OZRO_WINEPREFIX`.

`setup.sh` sigue en `patch/`. Instala Wine si hace falta, crea el prefix y abre `Setup.exe` para la resolución. La primera vez conviene correrlo en una terminal, porque puede pedir `sudo`.

Para jugar: doble clic en `OzRo`, o `./OzRo` en la carpeta del cliente.
Para cambiar resolución: `./setup.sh`.

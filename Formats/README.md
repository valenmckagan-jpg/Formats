# Formats

El sonido del CD, el casete, el reel to reel y el vinilo, de Nostalgic Plugins. VST3 para Windows 10 y 11 (64 bits).

## Compilarlo en GitHub

1. Descomprimí el zip.
2. Creá un repositorio público vacío: https://github.com/new
3. Tocá **uploading an existing file** y arrastrá todo lo que está **dentro** de la carpeta `Formats`, incluida la carpeta `.github`.
4. Tocá **Commit changes**.
5. En la pestaña **Actions**, esperá a que "Compilar Formats" quede en verde.
6. Entrá a esa compilación y, abajo, en **Artifacts**, descargá **INSTALADOR-Formats**.

Si en Actions no aparece nada, faltó la carpeta `.github`: **Add file > Create new file**, escribí `.github/workflows/compilar.yml` como nombre y pegá el contenido de ese archivo.

La guía de uso está en `LEEME.txt`.

## Licencias

Usa JUCE 8 (AGPLv3 o licencia JUCE). Las tipografías Geist y Michroma usan la SIL Open Font License, incluida en `Assets`.

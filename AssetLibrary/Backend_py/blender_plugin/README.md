# Asset Library for Blender

A Blender add-on (Blender 4.2 or later; tested on 5.3.0) that brings characters and clothes from the Asset Library database into Blender.

- **From the app:** File → Send to Blender (⌘B / Ctrl+B) imports the character and the clothes it's wearing.
- **Inside Blender:** in the 3D View sidebar (press N), the **Asset Library** tab lets you pick a character and clothes and import them, without the app.

## Install

1. In Blender, open Edit → Preferences → Add-ons, then use the ⌄ menu and choose **Install from Disk…**.
2. Pick `asset_library-1.0.0.zip` from this folder.
3. Keep Blender open. In the app, go to Settings → Plugins → Blender and press **Connect**.

The backend has to be running. The app starts it, or you can run `Backend_py/main.py` yourself.

## How it works

- The add-on downloads models from the backend (`http://127.0.0.1:8765`) into its cache folder, then imports them with Blender's own importers. Formats: glTF/GLB, OBJ, FBX, STL and PLY.
- Imports go into an **Asset Library** collection, with one child collection per model. Each object carries `assetlib_model_id` and `assetlib_category` custom properties.
- **Earlier imports** controls what happens to models imported before:
  - *Replace the same kind:* a new top replaces the imported top.
  - *Replace everything.*
  - *Keep them.*
- **Remove Imported** deletes only what the add-on imported.
- **Listener:** the add-on accepts outfits from the app on `127.0.0.1:8766`, on this computer only. You can change the port, or turn the listener off, in the add-on's preferences. The app uses `ASSETLIB_BLENDER_PORT` for the same port.
  - The app sends model IDs only. Blender downloads the files itself.
  - Requests from web pages are refused.
- **Remote backend:** if you point the add-on at a backend on another computer, Blender's *Allow Online Access* (Preferences → System) must be on.

## Rebuild the zip after changing the add-on

```sh
./build.sh
```

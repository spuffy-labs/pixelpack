# The app

`pixelpack-gui` creates and edits project files (`.pixp`), shows a live preview of the packed atlas and exports it. The command line packs the same project files, so what you see in the app is what your build produces.

## Projects and export

- **New / Open / Save / Save as** in the top bar (or Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+Shift+S) work on `.pixp` files. The full menu opens from the **PixelPack** wordmark. Drop a `.pixp` file on the window to open it.
- **Export** (Ctrl+E) writes the atlas and its data next to the project file, named after it: `hero.pixp` exports `hero.png` (or the chosen texture format) and `hero.json`, `hero.xml`, `hero.plist`, `hero.atlas` or the `hero/` folder, as the **Data format** in the Data section says. Saving the project under another name, or renaming the project file, renames the export too. A project that sets its own `output` is exported there instead. An unsaved project is saved first, so the atlas has a folder and a name. See [Data formats](data-formats.md).
- Settings the data format cannot describe are dimmed, with a note that says how PixelPack packs instead.
- The moon button next to **Export** (or **Dark mode** in the menu) switches to dark paper. The choice is saved in `preferences.toml`, in `~/.config/pixelpack/` on Linux (or `$XDG_CONFIG_HOME/pixelpack/`) and in `%APPDATA%\PixelPack\` on Windows.
- On Linux the file dialogs need `zenity` (or `kdialog`) at runtime; without it the app asks you to type the path.

## Version, updates and credits

The thin bar at the bottom of the window shows the version of the app.

- **Check for updates** asks GitHub for the latest release and says whether a newer one is available; click the result to open its download page. PixelPack connects only when you click, and never downloads or installs anything. On Linux the check needs `curl`.
- **Credits** lists the open-source projects PixelPack is built with, and their licenses.
- **Support PixelPack** opens the page to buy the author a coffee. If no browser can be opened, the link is copied to the clipboard instead.

## Smart folders

- Click **Add folder** to add a smart folder, or drop folders on the window. Each smart folder shows its images and subfolders as a tree.
- The atlas is repacked as soon as the settings change, or the files change on disk.
- The × on a folder row removes it from the project after a confirmation; the files stay on disk.
- Type in **Find sprites by name** to list the matching sprites without the folder structure. **Select all** (or Ctrl+A) selects them, for example every `_60` sprite to give them the same scale.
- The menu next to the search shows only the **Disabled**, **Scaled** or **9-slice** sprites, whether the setting is their own or comes from a folder. It works with the search, and while either is in use the number next to each smart folder counts its matching sprites, and smart folders with none are hidden. A 9-slice counts even when the data format cannot describe it. To enable every disabled sprite again, choose **Disabled**, **Select all**, then Ctrl+D.
- Rows show their settings: the scale (`×0.5`), `9-slice` and `off` for disabled sprites, in pink when the row sets them itself and in grey when they come from a folder. Folders show only their own settings, and a closed folder also counts the sprites inside with one, such as `2 off`. Disabled sprites and folders are dimmed.

## Atlas view

The **Atlas | Sprites | 9-Slice** switch in the top bar (Ctrl+1 / Ctrl+2 / Ctrl+3) changes the view. **Atlas** packs the sprites and previews the atlas.

- Hover a sprite to see its name and size. The magenta block of the [disabled sprites](#sprites-view) says how many sprites it stands for.
- Zoom with Alt + mouse wheel. Drag with the middle button, or turn on the hand button above the atlas and drag with the left button.
- Drag the lines between the panels to resize them.
- Double-click a sprite in the atlas or in the tree to open it in the Sprites view.

## Sprites view

**Sprites** is for the settings of single sprites and folders.

- Click a sprite or a folder in the tree or in the grid to select it. Ctrl adds to the selection, Shift selects a range, Ctrl+A selects every sprite shown, a click on an empty spot or Esc clears it.
- A folder or several sprites are shown as a grid; a double-click shows one sprite large (Alt + mouse wheel zooms, the middle button drags). The view reads the image files, so it works while the atlas is still packing.
- The right column has the image size, the size in the atlas and the **Scale** factor of the selection (0.01 to 1, with ×1.00, ×0.75, ×0.5 and ×0.25 presets). Setting the same scale as the parent folder (or 1) removes the sprite's own scale.
- **Disabled** in the right column (or Ctrl+D; in the Atlas view, Ctrl+D disables the sprite under the mouse) leaves the selected sprites and folders out of the atlas without deleting the files. The status bar names what was disabled or enabled, with an **Undo** link that restores the sprites as they were. **Disabled sprites** in the Sprites section of the settings chooses between a **Magenta placeholder**, which keeps their frames with their size and draws them from a magenta pixel, and **Remove**. See [Data formats](data-formats.md#disabled-sprites).

## 9-Slice view

**9-Slice** marks the borders of UI sprites, so the game can draw them at any size with sharp corners.

- Select one sprite to edit it: drag the four guides over the zoomed image (hold Shift to move the opposite guide too). The pink bands are the parts that stretch or repeat.
- **Add 9-slice** (or **Use 9-slice** in the right column) starts from the repeating middle found in the image, or from thirds. **Remove 9-slice** at the top right (or unticking **Use 9-slice**) packs the sprite like any other again. On a sprite that inherits the 9-slice of its folder, it turns it off for that sprite only.
- The preview next to the image draws the sprite at another size: drag its pink corner to resize it, double-click the corner to reset it. It switches between **Packed** (what the game draws), **Original** and **Difference** (pink where they differ). **Smooth** previews and measures with linear filtering, or nearest when off.
- Under the preview, **Middle in the atlas** sets how many pixels of the stretched middle the atlas keeps: drag the Width and Height sliders, or press **Auto** for the smallest middle that still looks the same (no pixel drifts more than 3/255). **Whole** keeps it all. The line below gives the size saved and the largest difference from the image, rated invisible, subtle or visible.
- The right column has the borders, **Detect the borders** (finds the rows and columns that look the same), the horizontal and vertical fill, the middle sizes and the **Content padding** (drawn in violet). With a folder or several sprites selected, it gives them all the same 9-slice.
- When the same image file is also in other folders, the view says how many identical copies are still packed without this 9-slice, and **Apply to the copies** gives it to them, so Stack identical sprites can store them once.

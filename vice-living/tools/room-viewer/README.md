# Vice Living Room Viewer

A page for the browser that shows the real rooms of every home Vice Living sells, measured in the game: walls, floors, stairs, doors and windows, built-in things and the house's own furniture. Use it to check a layout, to plan a design, or to build something for an add-on, without starting the game. The mod doesn't need it.

**Open `index.html`.** Nothing to install, and nothing leaves your PC.

| | |
|---|---|
| **Look** | Pick a layout at the top. Drag to turn, right button to move, wheel to zoom. **Cut off above** takes the roof and the upper floors away. |
| **Floor plan** | The home drawn from above, one square a meter: walls, built-in things, doors, and your design's pieces with their names. **Floor** picks the story. Pieces can be dragged here too. |
| **Walk** | **Tab** puts you inside: **W A S D**, drag to look, **R** and **F** for up and down. |
| **Open a design** | Drag a file from `ViceLiving\designs` onto the page. **Checks** lists every piece that's stuck in a wall, stands in a door's way, floats, or isn't in the shop, and says what it's stuck in. Click one to go to it. **Move it clear** slides it to the nearest place where it fits, with everything standing on it. |
| **Change it** | Click a piece and drag it. **Q** / **E** turn it, **Page Up** / **Page Down** raise and lower it, **Delete** takes it out. Type a name under **Add** for a new one: nearly all of the shop's 4,588 pieces, in their real size. |
| **Plan a house** | Pick one of the **empty lots** under Layout and build on it: floors, walls, doorframes, doors, stairs and roofs are in the list too (type `wall`, `floor`, `door`). Let go of a piece near another one and it moves flush with it. The orange line is the edge of the land, and you arrive at the bottom of the plan. To start from one of ours, open a file from `ViceLiving\designs-ready`. |
| **Save** | Writes a design file. Put it into `ViceLiving\designs` and it's under **Rearrange House > Home Designs** in every home with that layout (or on every lot of that size). Or put it into the `designs` folder of your [add-on](https://github.com/pictoe/vice-living/blob/main/vice-living/MAKE-YOUR-OWN-ADDON.md). |

The pieces are shown as boxes of their real size, not as models: none of the game's own files are in here.

## For modders

`rooms\<layout>.js` holds one scan: points with the direction their wall faces, in the home's own coordinates, and a list of what stands in it. The format is explained at `parseScan` in `index.html`. The numbers fit any mod that places things in these rooms.

To measure a room yourself: stand in it, and save a text file `command.txt` with the line `homes scan3d` in the `ViceLiving` folder. The game measures for a minute at most and writes `scan-<layout>.bin` there. Drop that file onto the page, or run `python make.py <ViceLiving folder> <sizes.txt>` to add it to the list.

You may use the viewer and the scans for your own mods and add-ons.

# Make your own add-on

An add-on puts your own things into Vice Living: furniture, clothes, outfits, home designs, businesses and cars. It's a folder with lists and pictures, never a program, so nobody needs to be a programmer to make one, and nobody has to trust a stranger's program to use one.

- [Use somebody's add-on](#use-an-add-on)
- [Make one inside the game](#make-one-inside-the-game): no files, no typing of lists
- [Make one by hand](#make-one-by-hand): every file and what goes in it
- [Your own files: textures, models, cars](#your-own-files)
- [Share it](#share-it)

## Use an add-on

1. Unzip it. You get a folder with a file `addon.txt` in it.
2. Put that folder into `ViceLiving\addons`. The `ViceLiving` folder is next to `ViceLiving.asi`, in your runner's `mods` or `plugins` folder.
3. Start the game. **Real Estate > Add-ons** on the phone lists it.

On its page you see what it adds, what was left out and why, and a switch. The switch counts from the next start of the game. If the game doesn't get going twice in a row, add-ons that are new since then are switched off by themselves.

What you bought from an add-on stays yours without it. Installing a new version of Vice Living keeps your add-ons.

## Make one inside the game

**Real Estate > Add-ons > Make an Add-on**, and give it a name. On its page:

| | |
|---|---|
| **Pick Things in the World** | Put the phone away, walk up to anything the furniture shop doesn't have and look at it. **E** adds it: name, price and a photo are made for you, and you can buy it at once. Hold **E** when you're done. |
| **This Home, As It Is** | The home you're standing in, with all you placed and moved, as a design for every home with the same rooms. |
| **What You Wear** | Your clothes as a whole outfit for the Boutique. |
| **A Business Where You Stand** | Stand in front of its door, choose what kind it is and give it a name. The kind sets its price. |

Everything lands in `ViceLiving\addons\<its name>`. Names, prices and departments can be changed there in Notepad, as below.

## Make one by hand

The folder `example-addon` in the download has a small one to copy from. Or make a folder in `ViceLiving\addons` and put in what you need; every file is optional. In the lists each line is one thing, parts are kept apart by `|`, and lines that start with `#` are notes to yourself.

```
ViceLiving\addons\Dockside\
    addon.txt
    furniture.txt
    outfits.txt
    businesses.txt
    cars.txt
    clothes\       your own clothes, with your own pictures on them
    designs\       home designs
    pictures\      a photo for each thing: its model's name, .jpg
    lang\          your texts in other languages
```

**addon.txt**

```
name = Dockside
author = you
version = 1.0
about = Crates, ropes and a bar by the water.
needs = 1.26
```

`needs` is the oldest Vice Living it works with.

**furniture.txt**: `department|model|name|price|kind|design`

```
Dockside|prop_am_crate_wood_04a|Fish Crate|45|Crates
Dockside|prop_am_crate_wood_04b|Fish Crate, Open|45|Crates|Fish Crate
```

The department can be one the shop has or a new one. `kind` groups pieces on the shop's shelf; pieces with the same `design` are one entry with several looks. Both can be left out. `model` is the game's own name for the object. The easiest way to find one is **Pick Things in the World**.

**outfits.txt**: `key|M or F|name|where it's worn|ITEM,ITEM,...` The items are the game's own numbers for clothes; let **What You Wear** write the line for you.

**businesses.txt**: `name|kind|x|y|z|area|price|income` Kinds: Gas Stations, Restaurants & Bars, Shops, Hotels & Motels, Clubs & Venues, Services. The spot is where you stand in front of its door.

**cars.txt**: `kind|model|name|price`

```
Sports|my_car|My Car|85000
```

Kinds: Super, Sports, Sports Classics, Muscle, Coupes & Sedans, SUVs & Pickups, Off-Road, Motorcycles & Bicycles, Vans & Buses, Industrial & Utility, Boats, Planes, Helicopters.

**clothes\\**: a clothes pack, as in [Make your own clothes](MAKE-YOUR-OWN-CLOTHES.md): T-shirts, jackets, caps and more with your own PNG pictures and colors.

**designs\\**: design files from **Rearrange House > Save This Home's Design**, out of `ViceLiving\designs`.

**lang\\**: `de-DE.txt`, `es-MX.txt`, `fr-FR.txt`, `pt-BR.txt`, `ru-RU.txt`, `tr-TR.txt`, `zh-CN.txt`, with lines `English text = translation`.

**pictures\\**: JPG, best 480 x 270 for furniture and cars. Without one the phone shows a plain tile.

## Your own files

| You have | How it gets in |
|---|---|
| **A picture or a pattern** | As a print or fabric on clothes: `clothes\` above. |
| **An outfit, a room, a shop idea** | Made in the game, or as lists. |
| **A car or an object of your own** (a 3D model) | The game needs the model's files first, and those are loaded by your runner or by a car loader, not by Vice Living. Once the game can show it, one line in `cars.txt` or `furniture.txt` with its model name puts it in the dealer or the shop, with a price, a photo and everything Vice Living does with the others: delivery, garages, insurance, resizing, Rearrange House. |

Say in your `about` line which loader somebody needs. If a model isn't there, the add-on still works: that one thing is left out, and its page says so.

Only share what you made yourself or are allowed to pass on. Models and textures out of other games aren't.

## Share it

Right-click the folder, **Compress to ZIP file**, and upload that. Whoever gets it does the three steps at the top.

Keep the folder's name the same in every new version, and write the version into `addon.txt` instead. The game knows its clothes, outfits and businesses by that name, so with a new one your players would have to buy them again.

Test it like a stranger would: move your folder away, unzip the file you're about to share, start the game, and look at its page on the phone. **Left Out** names every line that couldn't be read, with the file and the line number.

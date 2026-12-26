# Mega Man Legends PC 2.0-test4: notes for players

2.0-test4 is a test build of 2.0. It is the same game as 1.0 with new options; every one of them can be switched off in
the game's Options screen. The [player guide](playing.md) has every key, option and file.

## What is new since 2.0-test3

- **A player starts with the new way to play.** With no settings of your own, eight options are on from the first start:
  control scheme 2.0 (W, A, S, D move, the mouse or the right stick aims), Run and shoot, Fast loading, Save anywhere,
  Play timer, Skip cutscenes, Mash through text and Drops last longer. A row you set yourself in an earlier test build stays as
  you set it. To play as in 1.0, choose `1.0 (original)` under Options, Controls and set the seven rows of the Game
  page to Off.
- **Key bindings in the game.** Options, Controls, Key bindings: every button with its key, its mouse button and its
  controller button. OK on a cell waits for the new key; Escape ends the wait.
- **Readable key names.** Where the game names a button and you play with keyboard and mouse, it shows the key's own
  name (Space, L Shift, L-click), also after you changed a key. The Key bindings page shows the same names, each whole:
  `L Shift` where `Left Shift` has no room, with the whole name in the line below the list, and two keys of one button one
  under the other (`Enter,` over `KP Enter`). The mouse wheel is `Wheel up` and `Wheel down` (`Whl up`, `Whl down` where it is narrow).
- **Escape never closes the game.** In play it opens the START menu; there it goes back one step, and it leaves Options
  and the Key bindings page in one step. It also leaves the map, and goes back one step on the save screen, in the Support Car
  and in a shop's list. At a question it does what Triangle does: it backs out where the game lets you. To leave the game, choose
  **Quit game** in the START menu and answer Yes. At the title, Escape or Select asks the same question.
- **Save in the START menu** (Save anywhere): the entry Save, above Quit game. Continue then starts at the entrance of
  the area you saved in.
- **Lock-on in control scheme 2.0** (right click, or L2 with R2): Mega Man stands still, turns to the nearest target and
  shoots at it. When you let go he keeps facing that way, and your shots go as high or low as you aimed before.
- **The quick turn in 2.0** (Shift just after you start to move sideways or backwards) leaves him as the game turned him.
- **Drops last longer:** refractor shards and other dropped items lie about 10 seconds, then blink 2, twice the original time.
- **The play time is shown in the START menu only** (and in the save and load lists and at the end), not during play.
- **Renderer and Resolution in Options, Graphics:** the new renderer (High resolution) and its size no longer need the
  settings file.
- **Menus take the arrow keys and a mouse click** in both control schemes, and every help line of the Options pages says
  what the row does and when it takes effect.
- **A shopkeeper's talk shows no skip prompt:** there is nothing to skip there.

## The new renderer at 4x with FSR 1

1. Start the game. At the title choose Options (or START, Options in play) and turn to the Graphics page with R2 (the key 2).
2. Set **Renderer** to **High resolution**. It works at the next start: leave with Quit game and start the game again.
3. On the Graphics page again, set **Resolution** to **4x (1280x960)** and **Upscaler** to **FSR 1**. Both work at once.
4. Make the window larger than 1280x960, or press F11 for the whole screen: FSR 1 enlarges the picture from there.
   In a window of 1280x960 or smaller there is nothing to enlarge and you see the 4x picture as it is.

The same in the settings file (`~/.config/mml-pc/config-2.0.ini`; on Windows `%APPDATA%\mml-pc\config-2.0.ini`):

```ini
[options]
graphics.renderer=high
graphics.resolution=4x
graphics.upscaler=fsr1
```

If the graphics card cannot run the new renderer, the game starts with the original one and the Graphics page says why.
Smooth edges and Steady models (both off) are worth a try at 2x and above.

## What to try first

- New Game with keyboard and mouse: press Start (Return) in the opening scene and hold Space for three seconds to skip it;
  go through Roll's first texts with any of Space, E, F and left Shift.
- In the first ruin: walk and fire at once; hold right click near an enemy, let go, fire again.
- Beat an enemy and watch its drops: they lie about 10 seconds before they blink.
- START (Return or Escape): Save, Options with its four pages and the Key bindings page, Quit game. Change a key and
  look for its name in the game's texts.
- The same with a controller.

## Known

- The new renderer is new: tell us the card, the driver and what you saw if a picture is wrong. The original renderer
  is always there (Options, Graphics, Renderer).
- FSR 2 and FSR 3, the frame rate option and the upscaler's quality are not in this build; their rows are not shown.
- FSR 1 softens the menus' letters a little, because it works on the whole picture.
- A change of Renderer needs a new start of the game; everything else on the Graphics page works at once.
- The line below the Key bindings list names its buttons by their shapes (Cross: change, Square: clear) also when you play
  with the keyboard: Cross is Space and Square is F unless you changed them.
- At the title, the two little robots that walk across the screen are drawn in front of the Key bindings page when they
  pass it. Nothing else is wrong there.

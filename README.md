# SOCCER STARS

SOCCER STARS is a 2D football game made using C and Raylib.

The game has different modes, team selection, difficulty levels, tournament matches, a leaderboard, music, and a simple menu system.

## Features

- Quick Match
- Tournament Mode
- 1 Player and 2 Player modes
- Easy, Normal, and Hard difficulty
- Team selection
- Different team attack, defense, and power stats
- Football shooting and ball physics
- Player movement and collisions
- Tournament bracket and match progression
- Leaderboard
- How to Play section
- Music on/off option
- Credits section

## Controls

### Menu
- Mouse  - Move between options
- Enter / Space - Select
- Esc - Go back

### Team Selection
- Left / A - Previous team
- Right / D - Next team
- Enter / Space - Select team
- Backspace - Go back
- Esc - Go back

### Match
The exact controls are shown in the How to Play section inside the game.

## Project Files

- `main.c` - Main game and match logic
- `menu.c`, `menu.h` - Menu system
- `team_select.c`, `team_select.h` - Team selection
- `leaderboard.c`, `leaderboard.h` - Leaderboard system
- `tournament.c`, `tournament.h` - Tournament system
- `feedback.c`, `feedback.h` - Shot feedback
- `leaderboard.dat` - Saved leaderboard data
- `assets/` - Images, flags, sounds, and other game assets
## Requirements

- Windows
- GCC / MinGW
- Raylib

## How to Compile

Open PowerShell or Command Prompt in the project folder and run:

```powershell
gcc main.c menu.c team_select.c leaderboard.c tournament.c feedback.c -I ./raylib/include -L ./raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -o main.exe
```

Then run:

```powershell
.\main.exe
```

## Raylib Setup

The project expects Raylib to be available in:

```text
raylib/
├── include/
└── lib/
```

Make sure the required Raylib DLL is available when running the game if your Raylib setup needs one.

## Assets

The game uses images, flags, music, and sound effects stored in the `assets` folder.

Some of the resources used in the project are:

- Round/Circular Country Flags - PNGTree
- Direct/Rectangular Country Flags - Wikipedia
- Audio / Sound Effects - Pixabay
- Menu Music - Pixabay
- GTA: San Andreas Theme - MP3.pm
- Splash Screen Image - Adobe Stock
- Menu Background - WallpaperFlare

## Credits

Developers:

- Ruhmin
- Dip

## Notes

The leaderboard is saved in `leaderboard.dat`.

# Word Search Solver

Given a picture of a word search puzzle, the program locates each letter belonging to the grid 
and to the word list, recognizes them with a neural network, finds the words in the grid 
and displays the solved grid in a window.

> [!NOTE]
> **Target platform:** Windows (for compilation only)
> 
> Written in C with SDL2.

## How it works

1. **Greyscale** conversion with contrast stretching
2. **Median filter** (optional, 3×3) to remove noise
3. **Binarisation** with Otsu's automatic threshold
4. **Automatic rotation**: estimates the skew angle needed to straighten the image
5. **Detection** of the grid and of the word list
6. **Letter extraction** in a way that reconstructs original letter placement
7. **Normalization** of each letter to a 28×28 image
8. **Recognition** of each letter by the neural network, with the weights saved in `data.bin`
9. **Solving**: finds the start and end of each word in the grid, in the 8 directions
10. **Display** of the grid in a window, each word found circled in a different colour

## Neural network

784 inputs (28×28 pixels) → 128 hidden (ReLU) → 26 outputs (softmax), one output per letter.

The network gives, for each letter, the most likely letter and its confidence (probability between 0 and 1).

Its weights are stored in `data.bin`, at the root of the project.
They are created by the training (`main.exe train`):

1. **Dataset**: `make_training.py` draws every letter A-Z with the fonts of `C:\Windows\Fonts`,
6 variants per letter and per font (random size and small rotation)
2. Each letter goes through the **same steps as the program**: binarisation, crop to the letter, same normalization to 28×28
3. Images are saved in `training/` as `A_0.png`, `A_1.png`, ..., `Z_N.png`
4. **Training**: 10 epochs, one image at a time, learning rate 0.01 multiplied by 0.8 after each epoch
5. The weights are written in `data.bin`

> [!NOTE]
> Italic, symbol, handwritten and decorative fonts are excluded (list `EXCLUDED` in `make_training.py`).
> 
> The fonts used and the number of images per letter are written in `fonts_used.txt`.

## Requirements

- Windows (for compilation only)
- TDM-GCC-64 installed in `C:\TDM-GCC-64`
- SDL2 in `C:\SDL2`
- SDL2_image in `C:\SDL2_image`
- SDL2_ttf in `C:\SDL2_ttf`
- Arial Bold (`C:\Windows\Fonts\arialbd.ttf`), used to draw the letters in the window
- For the training only: Python 3 with Pillow (`pip install pillow`)

## Build

From the project folder, in the terminal (Powershell not GitBash):

```
C:\TDM-GCC-64\bin\mingw32-make.exe main.exe
C:\TDM-GCC-64\bin\mingw32-make.exe opti.exe
```

This creates the `output/` and `training/` folders if needed.
`opti.exe` is built with flag -O2, `main.exe` without.
> [!NOTE]
> Add as many C flags as needed in a new variable `CFLAGS`.

## Usage

```
.\main.exe .\input\image.png
.\main.exe .\input\image.png with
.\main.exe train
```

| Argument | Description |
|----------|-------------|
| `image.png` | Image of the word search puzzle |
| `with` | Optional. Applies a median filter |
| `train` | Generates `training/`, trains the network and writes `data.bin`, then stops |

The solved grid is displayed in a window. Close the window to quit.

> [!NOTE]
> `make_training.py` does not delete the old images of `training/`:
> run `mingw32-make untrain` before `main.exe train`, otherwise old and new images are mixed.
> 
> Training is much faster with `opti.exe train`.

## Output

Everything is written to the `output/` folder:

| File | Content |
|------|---------|
| `greyscaled.png` | Image after greyscale conversion |
| `filtered.png` | Image after the median filter (only with `with`) |
| `binarised.png` | Black and white image |
| `rotated.png` | Straightened image (only if a rotation was applied) |
| `grid.png` | Detected letter grid |
| `wordlist.png` | Detected word list |
| `grid/letter_N.png` | Letters of the grid, 28×28 |
| `wordlist/letter_N.png` | Letters of the word list, 28×28 |

With `train`, everything is written at the root of the project:

| File | Content |
|------|---------|
| `training/<LETTER>_N.png` | Training images, 28×28 |
| `fonts_used.txt` | Number of images (total and per letter), then the fonts used |
| `data.bin` | Weights of the network |

## Terminal output

The program also prints information in the terminal, in this order:

| Buffer | Description |
|------|---------|
| `Usage reminder` | printed at the launch |
| `threshold detected` | the threshold found by the binarisation |
| `angle detected` | the skew angle in degrees found for the rotation |
| `nb_rows` | the number of rows of letters |
| `nb_letters` | the number of letters, per row |
| `words found` | the number of words found in the grid |
| `profiling` | the time taken from the launch to the display, in ms |

Example:

```
*********************************************
Usage : main.exe image.png predica
	predica : with -> apply median filter
	predica is OPTIONAL

Or another usage : main.exe train
*********************************************

threshold detected : 142
angle detected : -1.500000

nb_rows : 3
nb_letters : 4
nb_letters : 4
nb_letters : 4

nb_rows : 2
nb_letters : 5
nb_letters : 3

2/2 words found

profiling : 812.47 ms
```

The first `nb_rows` block describes the grid, the second one the word list.

With `train`, the program prints the command that generates the dataset, then:

| Buffer | Description |
|------|---------|
| `training images` | the number of images loaded from `training/` |
| `epoch` | the loss and the accuracy of each epoch |

Example:

```
python make_training.py C:\Windows\Fonts 6
training images : 14573
epoch 1 : loss 0.270183 accuracy 93.78%
epoch 2 : loss 0.073972 accuracy 98.44%
...
epoch 10 : loss 0.025260 accuracy 99.63%
```

> [!NOTE]
> Errors are printed on stderr : `error : args` if the number of arguments is wrong
> 
> Or `error : grid not rectangular` if the rows of the detected grid do not all have the same number of letters
> 
> Or `error : cannot read data.bin` if the weights are missing (run `main.exe train` first)
> 
> Or `warning : make_training.py failed` if Python or Pillow is missing (the training goes on with the images already in `training/`)
> 
> Or `no image in training (expected training/A_0.png)` if `training/` is empty
> 
> Or the SDL error message if SDL, SDL_image or SDL_ttf fails to initialize, the image cannot be loaded or the font cannot be opened

## Cleaning

```
C:\TDM-GCC-64\bin\mingw32-make.exe clean
```

Deletes the generated images in `output/`. `main.exe` is kept, so you can run it on another image without recompiling.

```
C:\TDM-GCC-64\bin\mingw32-make.exe untrain
```

Deletes the training images in `training/` and `fonts_used.txt`. `data.bin` is kept, so the program still works.

```
C:\TDM-GCC-64\bin\mingw32-make.exe terminate
```

Deletes `main.exe`/`opti.exe`. The next build recompiles everything.

## Project structure

| File | Role |
|------|------|
| `main.c` | Entry point and processing pipeline |
| `processing.c/.h` | Greyscale, median filter, binarisation |
| `rotate.c/.h` | Automatic and manual rotation |
| `detection.c/.h` | Grid and word list detection, letter extraction |
| `ann.c/.h` | Neural network : loading of the weights, letter recognition |
| `train.c/.h` | Training of the network, saving of the weights |
| `solver.c/.h` | Finds the words in the grid |
| `reconstructed.c/.h` | Display of the solved grid in a window |
| `make_training.py` | Generates the training images from fonts |
| `data.bin` | Weights of the trained network |
| `misc.h` | Shared definitions |
| `Makefile` | Build and cleaning rules |

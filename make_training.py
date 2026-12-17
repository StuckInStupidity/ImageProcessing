import sys
import os
import math
import random
from PIL import Image, ImageDraw, ImageFont

DIMENSION = 28
BOX = 20
THRESHOLD = 128

EXCLUDED = [
    "italic", "oblique", "slanted", "math", "emoji", "symbol", "chorus", "dingbat",
    "wingding", "webding", "marlett", "mdl2", "icons", "mt extra", "bookshelf",
    "script", "brush", "hand", "print", "ink free", "gabriola", "kunstler",
    "vivaldi", "edwardian", "old english", "blackadder", "chiller", "jokerman",
    "curlz", "ravie", "harrington", "magneto", "parchment", "mistral", "pristina",
    "viner", "gigi", "snap", "stencil", "playbill", "showcard", "wide latin",
    "algerian", "castellar",
]


def clamp(value, low, high):
    if value < low:
        return low
    if value > high:
        return high
    return value


def threshold(value):
    if value <= THRESHOLD:
        return 0
    return 255


def invert(value):
    return 255 - value


def is_excluded(name):
    name = name.lower()
    for word in EXCLUDED:
        if word in name:
            return True
    return False


def normalize(letter): # same as normalize() in detection.c
    src_w, src_h = letter.size
    src = letter.load()

    result = Image.new("L", (DIMENSION, DIMENSION), 255)
    dst = result.load()

    biggest_side = max(src_w, src_h)
    scale = BOX / biggest_side
    new_w = int(src_w * scale + 0.5)
    new_h = int(src_h * scale + 0.5)
    if new_w < 1:
        new_w = 1
    if new_h < 1:
        new_h = 1
    offset_x = (DIMENSION - new_w) // 2
    offset_y = (DIMENSION - new_h) // 2

    for dy in range(new_h):
        for dx in range(new_w):
            # position of this pixel in the source letter
            sx = (dx + 0.5) * src_w / new_w - 0.5
            sy = (dy + 0.5) * src_h / new_h - 0.5
            x0 = math.floor(sx)
            y0 = math.floor(sy)
            fx = sx - x0
            fy = sy - y0
            x1 = clamp(x0 + 1, 0, src_w - 1)
            y1 = clamp(y0 + 1, 0, src_h - 1)
            x0 = clamp(x0, 0, src_w - 1)
            y0 = clamp(y0, 0, src_h - 1)

            mean = (1 - fx) * (1 - fy) * src[x0, y0]
            mean += fx * (1 - fy) * src[x1, y0]
            mean += (1 - fx) * fy * src[x0, y1]
            mean += fx * fy * src[x1, y1]

            dst[offset_x + dx, offset_y + dy] = int(mean + 0.5)

    return result


def render(font_path, character, size, angle):
    font = ImageFont.truetype(font_path, size)
    canvas = Image.new("L", (size * 3, size * 3), 255)
    drawer = ImageDraw.Draw(canvas)
    drawer.text((size, size // 2), character, fill=0, font=font)
    if angle != 0:
        canvas = canvas.rotate(angle, resample=Image.BILINEAR, fillcolor=255)
    binary = canvas.point(threshold)
    inverted = binary.point(invert)
    box = inverted.getbbox()
    if box is None:
        return None
    letter = binary.crop(box)
    pixels = letter.load()
    width, height = letter.size
    nb_black = 0
    for y in range(height):
        for x in range(width):
            if pixels[x, y] == 0:
                nb_black += 1
    if nb_black < 5:
        return None
    return letter


def has_real_letters(font_path):
    drawings = []
    for i in range(26):
        letter = render(font_path, chr(ord("A") + i), 40, 0)
        if letter is None:
            return False
        drawing = letter.tobytes()
        if drawing in drawings:
            return False
        drawings.append(drawing)
    return True


def find_fonts(fonts_folder):
    fonts = []
    for folder, subfolders, files in os.walk(fonts_folder):
        for file_name in files:
            lower_name = file_name.lower()
            if not (lower_name.endswith(".ttf") or lower_name.endswith(".otf") or lower_name.endswith(".ttc")):
                continue
            path = os.path.join(folder, file_name)
            try:
                family, style = ImageFont.truetype(path, 20).getname()
            except Exception:
                continue  # file that Pillow cannot read
            name = family + " " + style
            if is_excluded(name):
                continue
            fonts.append((path, name))
    return fonts


def clear_training():
    # old images would mix with the new ones
    for file_name in os.listdir("training"):
        if file_name.endswith(".png"):
            os.remove(os.path.join("training", file_name))


def main():
    if len(sys.argv) != 3:
        print("usage : python make_training.py fonts_folder variants")
        sys.exit(1)
    fonts_folder = sys.argv[1]
    variants = int(sys.argv[2])
    clear_training()
    fonts = find_fonts(fonts_folder)
    random.seed(0)
    counters = [0] * 26
    used_fonts = []
    for font_path, font_name in fonts:
        try:
            usable = has_real_letters(font_path)
        except Exception:
            usable = False
        if not usable:
            continue
        used_fonts.append(font_name)
        for label in range(26):
            character = chr(ord("A") + label)
            for variant in range(variants):
                size = random.randint(14, 48)
                angle = random.uniform(-6, 6)
                letter = render(font_path, character, size, angle)
                if letter is None:
                    continue
                image = normalize(letter).convert("RGB")
                file_name = "training/" + character + "_" + str(counters[label]) + ".png"
                image.save(file_name)
                counters[label] += 1

    used_fonts.sort()
    with open("fonts_used.txt", "w") as file:
        for font_name in used_fonts:
            file.write(font_name + "\n")
    total = 0
    for label in range(26):
        total += counters[label]
    print(str(total) + " images written in training/ (" + str(len(used_fonts)) + " fonts used, list in fonts_used.txt)")
    for label in range(26):
        print(chr(ord("A") + label) + " : " + str(counters[label]))


main()

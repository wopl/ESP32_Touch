"""Design perfect clock hands as pure pixel art."""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "tools" / "out"

SPRITE_SIZE = 90
PIVOT = 45

def create_sprite(draw_func) -> np.ndarray:
    """Create a sprite by calling draw_func(image_array)."""
    sprite = np.zeros((SPRITE_SIZE, SPRITE_SIZE, 4), dtype=np.uint8)
    draw_func(sprite)
    return sprite


def to_bgra(sprite: np.ndarray) -> np.ndarray:
    """Convert RGBA to BGRA (device format)."""
    bgra = np.zeros_like(sprite)
    bgra[..., 0] = sprite[..., 2]  # B = R
    bgra[..., 1] = sprite[..., 1]  # G = G
    bgra[..., 2] = sprite[..., 0]  # R = B
    bgra[..., 3] = sprite[..., 3]  # A = A
    return bgra.astype(np.uint8)


def draw_hour_hand(sprite: np.ndarray):
    """Hour hand: thick white vertical line, 16px long from pivot."""
    # Vertical line from (45,29) to (45,45), 2px wide, white
    for y in range(29, 46):
        for x in range(44, 46):
            sprite[y, x] = [255, 255, 255, 255]


def draw_minute_hand(sprite: np.ndarray):
    """Minute hand: thin white vertical line, 24px long from pivot."""
    # Vertical line from (45,21) to (45,45), 1px wide, white
    for y in range(21, 46):
        sprite[y, 45] = [255, 255, 255, 255]


def draw_second_hand(sprite: np.ndarray):
    """Second hand: very thin cyan vertical line, 28px long from pivot."""
    # Vertical line from (45,17) to (45,45), 1px wide, cyan
    # Cyan in RGBA: (0, 255, 255, 255)
    cyan = [0, 255, 255, 255]  # RGBA
    for y in range(17, 46):
        sprite[y, 45] = cyan


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    
    hands = {
        "hour": (draw_hour_hand, "Hour hand"),
        "minute": (draw_minute_hand, "Minute hand"),
        "second": (draw_second_hand, "Second hand"),
    }
    
    for name, (draw_func, desc) in hands.items():
        sprite = create_sprite(draw_func)
        bgra = to_bgra(sprite)
        filepath = OUT / f"home_clock_{name}.bin"
        filepath.write_bytes(bgra.tobytes())
        print(f"Saved {name:6s}: {desc}")
        
        Image.fromarray(sprite).save(OUT / f"home_clock_{name}_preview.png")

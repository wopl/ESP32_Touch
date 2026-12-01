"""Builds the live clock assets for the home screen from the glass reference image.

Steps: locate hub and hands, remove them from the dial (patching ticks that the hands cover),
write a patched device background and cut the hands as rotatable ARGB8888 sprites.
"""
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / "backups" / "home_glass_shoulder_cam_reference.png"
SCALE = 480 / 1024

# Rough hub position in the 1024 reference; refined from the blue hub below.
HUB_GUESS = (512.5, 219.0)
DIAL_RADIUS = 88  # reference pixels, inner edge of the bezel ring


def load_reference() -> np.ndarray:
    return np.asarray(Image.open(REFERENCE).convert("RGB"), dtype=np.float32)


def luminance(image: np.ndarray) -> np.ndarray:
    return image @ np.array([0.299, 0.587, 0.114], dtype=np.float32)


def find_hub(image: np.ndarray):
    x0, y0 = int(HUB_GUESS[0]) - 24, int(HUB_GUESS[1]) - 24
    crop = image[y0:y0 + 48, x0:x0 + 48]
    blue = (crop[..., 2] > 170) & (crop[..., 0] < 110) & (crop[..., 1] > 90)
    ys, xs = np.nonzero(blue)
    return x0 + xs.mean() + 0.5, y0 + ys.mean() + 0.5


def hand_angle(mask: np.ndarray, hub, rmin: float, rmax: float) -> float:
    """Returns the clockwise angle (degrees, 0 = up) of the pixels in the radial band."""
    ys, xs = np.nonzero(mask)
    dx, dy = xs + 0.5 - hub[0], ys + 0.5 - hub[1]
    distance = np.hypot(dx, dy)
    keep = (distance > rmin) & (distance < rmax)
    dx, dy = dx[keep], dy[keep]
    # Direction of the principal axis, oriented away from the hub.
    cov = np.cov(np.vstack([dx, dy]))
    values, vectors = np.linalg.eigh(cov)
    axis = vectors[:, np.argmax(values)]
    if axis @ np.array([dx.mean(), dy.mean()]) < 0:
        axis = -axis
    return float(np.degrees(np.arctan2(axis[0], -axis[1])) % 360)


def analyse(image: np.ndarray):
    hub = find_hub(image)
    lum = luminance(image)
    yy, xx = np.mgrid[0:image.shape[0], 0:image.shape[1]]
    radius = np.hypot(xx + 0.5 - hub[0], yy + 0.5 - hub[1])
    inside = radius < DIAL_RADIUS - 4
    cyan = inside & (image[..., 1] - image[..., 0] > 70) & (image[..., 2] > 150)
    white = inside & (lum > 150) & (radius > 14)
    # The hands are the white components that start next to the hub; ticks and numerals do not.
    count, labels, stats, _ = cv2.connectedComponentsWithStats(white.astype(np.uint8), 8)
    big = [i for i in range(1, count)
           if stats[i, cv2.CC_STAT_AREA] > 150 and radius[labels == i].min() < 22]
    return hub, cyan, white, labels, big, stats


CANVAS = 110          # reference pixels, hub in the middle (reduced to make hands smaller)
SPRITE = 90           # device pixels
PIVOT = 45
OUT = ROOT / "tools" / "out"


def lanczos(array: np.ndarray, size: int) -> np.ndarray:
    """Downscale like the original device bitmap (PIL Lanczos), per float channel."""
    if array.ndim == 2:
        return np.asarray(Image.fromarray(array.astype(np.float32), "F").resize((size, size), Image.LANCZOS))
    return np.dstack([lanczos(array[..., i], size) for i in range(array.shape[2])])


def dilate(mask: np.ndarray, radius: int) -> np.ndarray:
    kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * radius + 1, 2 * radius + 1))
    return cv2.dilate(mask.astype(np.uint8), kernel) > 0


def build():
    image = load_reference()
    hub, cyan, white, labels, big, stats = analyse(image)
    lum = luminance(image)
    yy, xx = np.mgrid[0:image.shape[0], 0:image.shape[1]]
    radius = np.hypot(xx + 0.5 - hub[0], yy + 0.5 - hub[1])

    # Extract hand masks and measure their angles
    parts_raw = {}
    for i in big:
        angle = hand_angle(labels == i, hub, 18, 90)
        parts_raw["hour" if 200 < angle < 340 else "minute"] = (labels == i, angle)
    second_angle = hand_angle(cyan, hub, 14, 90)
    # Second hand: cyan body plus the white core and the short counterweight on the far side.
    along = np.cos(np.radians(second_angle)) * (-(yy + 0.5 - hub[1])) + \
        np.sin(np.radians(second_angle)) * (xx + 0.5 - hub[0])
    across = np.abs(np.cos(np.radians(second_angle)) * (xx + 0.5 - hub[0]) -
                    np.sin(np.radians(second_angle)) * (-(yy + 0.5 - hub[1])))
    second = (radius < DIAL_RADIUS - 4) & (across < 4.5) & (along > -32) & (along < 79) & \
        (image[..., 1] - image[..., 0] > 40)
    for other in ("hour", "minute"):
        second &= ~dilate(parts_raw[other][0], 2)
    parts_raw["second"] = (second, second_angle)

    # Rotate all hands to point up (0°) before sprite generation
    # This way, sprites are stored at a canonical orientation and rotated at runtime
    parts = {}
    for name, (mask, angle) in parts_raw.items():
        # Store mask and store angle for later C++ code
        parts[name] = (mask, angle)
        print(f"{name:6s} hand angle: {angle:7.2f}°")

    union = np.zeros(lum.shape, bool)
    for name, (mask, _) in parts.items():
        union |= dilate(mask, 7)
    hub_disc = radius < 14
    union |= hub_disc
    union &= radius < DIAL_RADIUS - 2

    source8 = np.clip(image, 0, 255).astype(np.uint8)
    clean = cv2.inpaint(source8, union.astype(np.uint8) * 255, 6, cv2.INPAINT_TELEA).astype(np.float32)
    # Homogeneous fill: smooth polynomial surface of the dial plus a heavily smoothed local residual.
    lum_all = luminance(image)
    fit_valid = ~dilate(union, 2) & (radius < DIAL_RADIUS - 12) & (lum_all < 80)
    ny, nx = np.nonzero(fit_valid)
    sel = slice(None, None, 3)
    u = (nx[sel] + 0.5 - hub[0]) / DIAL_RADIUS
    v = (ny[sel] + 0.5 - hub[1]) / DIAL_RADIUS
    terms = [(i, j) for i in range(5) for j in range(5 - i)]
    design = np.stack([u ** i * v ** j for i, j in terms], axis=1)
    gu, gv = (xx + 0.5 - hub[0]) / DIAL_RADIUS, (yy + 0.5 - hub[1]) / DIAL_RADIUS
    full = np.stack([gu ** i * gv ** j for i, j in terms], axis=-1)
    surface = np.zeros_like(image)
    for channel in range(3):
        coefficients, *_ = np.linalg.lstsq(design, image[ny[sel], nx[sel], channel], rcond=None)
        surface[..., channel] = full @ coefficients
    valid = (fit_valid).astype(np.float32)
    weights = np.maximum(cv2.GaussianBlur(valid, (0, 0), 6), 0.02)[..., None]
    residual = cv2.GaussianBlur((image - surface) * valid[..., None], (0, 0), 6) / weights
    clean[union] = (surface + residual)[union]

    # Outer zone (ticks, bezel): copy the same sector from a rotated dial; ticks repeat every 30 degrees.
    outer = union & (radius > 50)
    free = ~dilate(union, 3)
    # Numerals sit at 12/3/6/9 and must not be copied into tick positions.
    angle_cw = np.degrees(np.arctan2(xx + 0.5 - hub[0], -(yy + 0.5 - hub[1]))) % 360
    numeral = (np.abs(((angle_cw + 45) % 90) - 45) < 14) & (radius > 40)
    free &= ~numeral
    hub_index = (hub[0] - 0.5, hub[1] - 0.5)
    for turn in (60, -60, 120, -120, 90, -90):
        matrix = cv2.getRotationMatrix2D(hub_index, turn, 1.0)
        rotated = cv2.warpAffine(image.astype(np.float32), matrix, image.shape[1::-1], flags=cv2.INTER_CUBIC)
        usable = cv2.warpAffine(free.astype(np.float32), matrix, image.shape[1::-1], flags=cv2.INTER_LINEAR) > 0.99
        take = outer & usable
        brighter = np.clip((luminance(rotated) - luminance(clean) - 6) / 20, 0, 1)
        weight = (take * brighter)[..., None]
        clean[:] = clean * (1 - weight) + rotated * weight
        outer &= ~take
    return image, clean, parts, hub, union, radius


def measure_sprite_angle(sprite: np.ndarray, threshold: float = 100.0) -> float:
    """Measure the actual angle of a hand sprite by finding the farthest opaque pixel from the pivot."""
    pivot = PIVOT
    alpha = sprite[..., 3]
    opaque = alpha > threshold
    if not np.any(opaque):
        return 0.0
    yy, xx = np.nonzero(opaque)
    dx = xx + 0.5 - pivot
    dy = -(yy + 0.5 - pivot)
    distances = np.hypot(dx, dy)
    max_idx = np.argmax(distances)
    angle = np.degrees(np.arctan2(dx[max_idx], dy[max_idx])) % 360
    return angle


def make_sprites(image, clean, parts, hub, radius):
    """Generate sprite sheets with hands pointing straight up (0 degrees).
    
    Extract a fixed 90x90 region around the hub, rotate it so the hand points up,
    then downsample cleanly.
    """
    cyan_mask = parts["second"][0] & (image[..., 1] - image[..., 0] > 120) & (image[..., 2] > 200)
    second_color = np.median(image[cyan_mask], axis=0)
    print("second colour", second_color)
    
    sprites = {}
    layers = {}
    
    for name, (mask, angle) in parts.items():
        region = dilate(mask, 3) & (radius > 10 if name != "second" else radius > 0)
        if name == "second":
            region &= dilate((image[..., 1] - image[..., 0] > 25) & mask, 1)
        diff = image - clean
        color = np.array([255.0, 255.0, 255.0]) if name != "second" else second_color
        direction = color - clean
        norm = (direction ** 2).sum(-1) + 1e-3
        alpha = np.clip((diff * direction).sum(-1) / norm, 0, 1) * region
        layers[name] = (alpha, angle, region)
    
    hub_alpha = np.clip((11.5 - radius) / 1.5, 0, 1)
    hub_region = radius < 14
    hub_region &= (image[..., 1] - image[..., 0] < 25)
    layers["hub"] = (hub_alpha, 0.0, hub_region)

    for name, (alpha, angle, region) in layers.items():
        # Build the sprite layer
        premult = (image - (1 - alpha)[..., None] * clean) * region[..., None] if name != "hub" else image * alpha[..., None]
        stack = np.dstack([premult, alpha * 255.0]).astype(np.float32)
        
        # Extract a 192x192 region centered on hub (this is CANVAS size)
        # The hub is at hub_index; we want CANVAS pixels from -CANVAS/2 to +CANVAS/2 around it
        hub_index = (hub[0] - 0.5, hub[1] - 0.5)
        x0 = int(np.round(hub_index[0] - CANVAS / 2))
        y0 = int(np.round(hub_index[1] - CANVAS / 2))
        x1 = x0 + CANVAS
        y1 = y0 + CANVAS
        
        # Clamp to image bounds
        x0_clamped = max(0, x0)
        y0_clamped = max(0, y0)
        x1_clamped = min(stack.shape[1], x1)
        y1_clamped = min(stack.shape[0], y1)
        
        # Create a padded canvas
        patch = np.zeros((CANVAS, CANVAS, stack.shape[2]), dtype=stack.dtype)
        px0 = x0_clamped - x0
        py0 = y0_clamped - y0
        px1 = px0 + (x1_clamped - x0_clamped)
        py1 = py0 + (y1_clamped - y0_clamped)
        patch[py0:py1, px0:px1] = stack[y0_clamped:y1_clamped, x0_clamped:x1_clamped]
        
        # Rotate the patch so the hand points up (0°)
        # We rotate by -angle to bring the hand from 'angle' to 0°
        center = (CANVAS / 2 - 0.5, CANVAS / 2 - 0.5)
        rot_angle = -angle  # negative: rotate backwards to 0°
        matrix = cv2.getRotationMatrix2D(center, rot_angle, 1.0)
        rotated = cv2.warpAffine(patch, matrix, (CANVAS, CANVAS), flags=cv2.INTER_CUBIC)
        
        # Downsample to 90x90
        out = lanczos(rotated, SPRITE)
        
        # Measure the result
        measured = measure_sprite_angle(out)
        print(f"{name:6s} sprite: rotated by {rot_angle:7.2f}°, measured angle {measured:7.2f}°")
        
        sprites[name] = out
    return sprites


def to_bgra(sprite: np.ndarray) -> np.ndarray:
    alpha = np.clip(sprite[..., 3], 0, 255)
    safe = np.maximum(alpha, 1e-3)[..., None] / 255.0
    rgb = np.clip(sprite[..., :3] / safe, 0, 255)
    rgb[alpha < 12] = 0
    alpha = np.where(alpha < 12, 0, alpha)
    return np.dstack([rgb[..., 2], rgb[..., 1], rgb[..., 0], alpha]).round().astype(np.uint8)


def decode565(data: bytes) -> np.ndarray:
    words = np.frombuffer(data, dtype="<u2").reshape(480, 480)
    r = (words >> 11) & 31
    g = (words >> 5) & 63
    b = words & 31
    return np.dstack([(r * 255 + 15) // 31, (g * 255 + 31) // 63, (b * 255 + 15) // 31]).astype(np.float32)


def encode565(rgb: np.ndarray) -> np.ndarray:
    r = np.clip(rgb[..., 0].round(), 0, 255).astype(np.uint16)
    g = np.clip(rgb[..., 1].round(), 0, 255).astype(np.uint16)
    b = np.clip(rgb[..., 2].round(), 0, 255).astype(np.uint16)
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def render(background: np.ndarray, sprites, angles, origin) -> np.ndarray:
    result = background.copy()
    for name in ("hour", "minute", "second", "hub"):
        sprite = sprites[name]
        rot = cv2.getRotationMatrix2D((PIVOT - 0.5, PIVOT - 0.5), -angles.get(name, 0.0), 1.0)
        warped = cv2.warpAffine(sprite, rot, (SPRITE, SPRITE), flags=cv2.INTER_LINEAR)
        alpha = warped[..., 3:4] / 255.0
        x, y = origin
        region = result[y:y + SPRITE, x:x + SPRITE]
        region[:] = warped[..., :3] + (1 - alpha) * region
    return result


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    image, clean, parts, hub, union, radius = build()
    for name, (_, angle) in parts.items():
        print(name, round(angle, 2))
    Image.fromarray(clean.astype(np.uint8)[60:390, 340:690]).resize((1050, 990), Image.LANCZOS).save(OUT / "clean.png")
    sprites = make_sprites(image, clean, parts, hub, radius)

    old_path = ROOT / "backups" / "home-clock-before" / "home_glass_background_rgb565.bin"
    old_data = old_path.read_bytes()
    old = decode565(old_data)
    words_old = np.frombuffer(old_data, dtype="<u2").reshape(480, 480)

    # Glass of the clock tile comes from the Night tile (same geometry, 138 px to the right);
    # only the dial itself (hands removed) is kept from the clock tile.
    tile_x, tile_y, tile_size, pitch = 189, 52, 102, 138
    tile = (slice(tile_y, tile_y + tile_size), slice(tile_x, tile_x + tile_size))
    night = (slice(tile_y, tile_y + tile_size), slice(tile_x + pitch, tile_x + pitch + tile_size))
    glass = old.copy()
    glass[tile] = old[night]
    dial = lanczos(clean, 480)
    dev_y, dev_x = np.mgrid[0:480, 0:480]
    dev_r = np.hypot(dev_x + 0.5 - hub[0] * SCALE, dev_y + 0.5 - hub[1] * SCALE)
    weight = np.clip((DIAL_RADIUS * SCALE + 1.5 - dev_r) / 2.0, 0, 1)[..., None]
    new = glass * (1 - weight) + dial * weight
    changed = np.zeros((480, 480), bool)
    changed[tile] = True
    words_new = np.where(changed, encode565(new), words_old).astype("<u2")
    (OUT / "home_glass_background_rgb565.bin").write_bytes(words_new.tobytes())
    print("changed px", int(changed.sum()))

    hub_dev = (hub[0] * SCALE, hub[1] * SCALE)
    origin = (round(hub_dev[0] - PIVOT), round(hub_dev[1] - PIVOT))  # hub lands on an integer pixel edge
    print("hub device", hub_dev, "origin", origin)
    angles = {name: a for name, (_, a) in parts.items()}
    angles["hub"] = 0.0
    background = decode565(words_new.tobytes())
    simulated = render(background, sprites, angles, origin)
    x0, y0 = 180, 45
    pair = np.hstack([old[y0:y0 + 120, x0:x0 + 120], simulated[y0:y0 + 120, x0:x0 + 120],
                      np.abs(old - simulated)[y0:y0 + 120, x0:x0 + 120] * 4])
    Image.fromarray(np.clip(pair, 0, 255).astype(np.uint8)).resize((1440, 480), Image.NEAREST).save(OUT / "compare.png")
    print("mean abs diff in clock", float(np.abs(old - simulated)[y0:y0 + 120, x0:x0 + 120].mean()))
    for name, sprite in sprites.items():
        (OUT / f"home_clock_{name}.bin").write_bytes(to_bgra(sprite).tobytes())



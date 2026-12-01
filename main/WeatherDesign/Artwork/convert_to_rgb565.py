#!/usr/bin/env python3
# #############################################################################
# ##                                                                         ##
# ## convert_to_rgb565.py                    (c) Wolfram Plettscher 12/2026 ##
# ##                                                                         ##
# #############################################################################

"""
Convert PNG weather artwork to RGB565 binary format.

Input: PNG files in WeatherDesign/Artwork/
Output: .bin files in WeatherDesign/Artwork/Raw/

Format: RGB565 little-endian (480×480 × 2 bytes = 460.800 bytes)
"""

from PIL import Image
import os
import numpy as np

def png_to_rgb565_bin(png_path, bin_path):
    """Convert a PNG to RGB565 binary format."""
    img = Image.open(png_path).convert('RGB')
    
    if img.size != (480, 480):
        raise ValueError(f"Image must be 480×480, got {img.size}")
    
    # Convert to numpy array
    data = np.array(img, dtype=np.uint8)
    
    # Convert RGB to RGB565 little-endian
    # RGB565: RRRRRGGGGGGBBBBB (16 bits)
    r = (data[:, :, 0] >> 3).astype(np.uint16)  # 5 bits
    g = (data[:, :, 1] >> 2).astype(np.uint16)  # 6 bits
    b = (data[:, :, 2] >> 3).astype(np.uint16)  # 5 bits
    
    # Combine: RGB565 = (R << 11) | (G << 5) | B
    rgb565 = (r << 11) | (g << 5) | b
    
    # Convert to little-endian bytes
    rgb565_bytes = rgb565.astype(np.uint16).tobytes()
    
    # Verify size
    if len(rgb565_bytes) != 460800:
        raise ValueError(f"Expected 460800 bytes, got {len(rgb565_bytes)}")
    
    # Write to file
    os.makedirs(os.path.dirname(bin_path), exist_ok=True)
    with open(bin_path, 'wb') as f:
        f.write(rgb565_bytes)
    
    print(f"✓ {os.path.basename(png_path)} → {os.path.basename(bin_path)} ({len(rgb565_bytes)} bytes)")

def main():
    base_dir = os.path.dirname(__file__)
    artwork_dir = base_dir  # WeatherDesign/Artwork/
    raw_dir = os.path.join(artwork_dir, 'Raw')
    
    os.makedirs(raw_dir, exist_ok=True)
    
    # Find all PNG files
    png_files = [f for f in os.listdir(artwork_dir) if f.endswith('.png')]
    
    if not png_files:
        print(f"No PNG files found in {artwork_dir}")
        return
    
    print(f"Converting {len(png_files)} PNG files to RGB565...\n")
    
    for png_file in sorted(png_files):
        png_path = os.path.join(artwork_dir, png_file)
        bin_file = png_file.replace('.png', '.bin')
        bin_path = os.path.join(raw_dir, bin_file)
        
        try:
            png_to_rgb565_bin(png_path, bin_path)
        except Exception as e:
            print(f"✗ Error converting {png_file}: {e}")
    
    print(f"\nDone! All .bin files in {os.path.basename(raw_dir)}/")

if __name__ == '__main__':
    main()

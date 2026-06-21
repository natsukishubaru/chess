#!/usr/bin/env python3
"""
Generate simple SVG chess piece placeholders and convert to PNG.
Requires: cairosvg  (pip install cairosvg)

Usage:
    python3 scripts/generate_piece_svgs.py --out assets/pieces
"""

import argparse
import os

# SVG templates for each piece (simple, clean designs)
PIECES_SVG: dict[str, str] = {
    # Pawn
    "P": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <circle cx="22.5" cy="12" r="7"/>
    <rect x="14" y="22" width="17" height="3" rx="1.5"/>
    <rect x="11" y="35" width="23" height="5" rx="2"/>
    <polygon points="14,25 18,35 27,35 31,25"/>
  </g>
</svg>""",
    # Knight
    "N": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <rect x="10" y="35" width="25" height="5" rx="2"/>
    <path d="M 22 10 C 18 10 12 16 12 25 L 12 30 L 33 30 L 33 22 C 33 14 28 8 22 10 Z"/>
    <circle cx="27" cy="15" r="3"/>
    <circle cx="20" cy="18" r="2"/>
  </g>
</svg>""",
    # Bishop
    "B": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <rect x="11" y="35" width="23" height="5" rx="2"/>
    <ellipse cx="22.5" cy="27" rx="9" ry="8"/>
    <ellipse cx="22.5" cy="15" rx="5" ry="7"/>
    <circle cx="22.5" cy="8" r="3"/>
    <line x1="22.5" y1="5" x2="22.5" y2="2" stroke-width="2"/>
  </g>
</svg>""",
    # Rook
    "R": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <rect x="10" y="35" width="25" height="5" rx="1"/>
    <rect x="13" y="22" width="19" height="14"/>
    <rect x="10" y="7" width="6" height="10"/>
    <rect x="19" y="7" width="7" height="10"/>
    <rect x="29" y="7" width="6" height="10"/>
    <rect x="13" y="14" width="19" height="3"/>
  </g>
</svg>""",
    # Queen
    "Q": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <rect x="10" y="35" width="25" height="5" rx="2"/>
    <rect x="13" y="30" width="19" height="6"/>
    <polygon points="7,14 12,28 22.5,22 33,28 38,14 22.5,18"/>
    <circle cx="7" cy="11" r="4"/>
    <circle cx="22.5" cy="8" r="4"/>
    <circle cx="38" cy="11" r="4"/>
  </g>
</svg>""",
    # King
    "K": """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 45 45">
  <g fill="{fill}" stroke="{stroke}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
    <rect x="10" y="35" width="25" height="5" rx="2"/>
    <rect x="13" y="28" width="19" height="8"/>
    <polygon points="13,28 22.5,14 32,28"/>
    <rect x="20" y="1" width="5" height="12" rx="1"/>
    <rect x="15" y="5" width="15" height="4" rx="1"/>
  </g>
</svg>""",
}


def generate(out_dir: str) -> None:
    os.makedirs(out_dir, exist_ok=True)
    try:
        import cairosvg  # type: ignore
    except ImportError:
        print("cairosvg not found — install with:  pip install cairosvg")
        print("Generating SVGs only (no PNG conversion).")
        cairosvg = None  # type: ignore

    colors = {
        "w": {"fill": "#F0F0E6", "stroke": "#444444"},
        "b": {"fill": "#1E1E1E", "stroke": "#C0C0C0"},
    }
    piece_letters = {"P": "P", "N": "N", "B": "B", "R": "R", "Q": "Q", "K": "K"}

    for prefix, col in colors.items():
        for letter, template in PIECES_SVG.items():
            svg = template.format(**col)
            svg_path = os.path.join(out_dir, f"{prefix}{letter}.svg")
            png_path = os.path.join(out_dir, f"{prefix}{letter}.png")

            with open(svg_path, "w") as f:
                f.write(svg)

            if cairosvg:
                cairosvg.svg2png(
                    url=svg_path,
                    write_to=png_path,
                    output_width=90,
                    output_height=90,
                )
                os.remove(svg_path)
                print(f"  Generated {png_path}")
            else:
                print(f"  Generated {svg_path} (SVG only)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate chess piece images")
    parser.add_argument("--out", default="assets/pieces", help="Output directory")
    args = parser.parse_args()
    generate(args.out)
    print("Done.")

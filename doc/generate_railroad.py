#!/usr/bin/env python3
"""
Generate railroad (syntax) diagrams for the FHiCL grammar.

Uses the 'railroad-diagrams' library by Tab Atkins:
    pip install railroad-diagrams

Produces:
    doc/fhicl_railroad.html   — all diagrams in one HTML page
    doc/railroad/              — individual SVG files per non-terminal

Usage:
    cd <repo-root>
    python3 doc/generate_railroad.py
"""

import os
import shutil
import subprocess
import sys
import tempfile

try:
    from railroad import (
        Diagram,
        Choice,
        Comment,
        Group,
        NonTerminal,
        OneOrMore,
        Optional,
        Sequence,
        Skip,
        Stack,
        Terminal,
        ZeroOrMore,
    )
except ImportError:
    print("ERROR: 'railroad-diagrams' package not found.", file=sys.stderr)
    print("Install with:  pip install railroad-diagrams", file=sys.stderr)
    sys.exit(1)


# ======================================================================
# Helper
# ======================================================================

def T(text):
    """Terminal (keyword / literal)."""
    return Terminal(text)


def NT(text):
    """Non-terminal reference."""
    return NonTerminal(text)


# ======================================================================
# Grammar rules — one diagram per non-terminal
# ======================================================================

rules = {}

# --- document ---
rules["document"] = Diagram(
    Stack(
        Sequence(
            ZeroOrMore(NT("prolog"), Comment("0 or more")),
        ),
        Sequence(
            ZeroOrMore(NT("body_entry"), Comment("0 or more")),
        ),
    ),
    type="complex",
)

# --- prolog ---
rules["prolog"] = Diagram(
    Sequence(
        T("BEGIN_PROLOG"),
        ZeroOrMore(NT("prolog_entry")),
        T("END_PROLOG"),
    ),
    type="complex",
)

# --- prolog_entry ---
rules["prolog_entry"] = Diagram(
    Choice(
        0,
        Sequence(NT("qualname"), NT("binding"), NT("value")),
        Sequence(NT("qualname"), T(":"), T("@erase")),
        Sequence(T("@table::"), NT("qualname")),
    ),
    type="complex",
)

# --- body_entry ---
rules["body_entry"] = Diagram(
    Choice(
        0,
        Sequence(NT("qualname"), NT("binding"), NT("value")),
        Sequence(NT("qualname"), T(":"), T("@erase")),
        Sequence(T("@table::"), NT("qualname")),
    ),
    type="complex",
)

# --- qualname ---
rules["qualname"] = Diagram(
    Sequence(
        Choice(0, T("NAME"), T("DOTTED_NAME")),
        ZeroOrMore(
            Choice(
                0,
                Sequence(T("."), T("NAME")),
                Sequence(T("["), T("UINT"), T("]")),
            ),
        ),
    ),
    type="complex",
)

# --- binding ---
rules["binding"] = Diagram(
    Sequence(
        Optional(NT("binding_modifier")),
        T(":"),
    ),
    type="complex",
)

# --- binding_modifier ---
rules["binding_modifier"] = Diagram(
    Choice(
        0,
        T("@protect_ignore"),
        T("@protect_error"),
    ),
    type="complex",
)

# --- value ---
rules["value"] = Diagram(
    Choice(
        0,
        T("@nil"),
        NT("boolean"),
        NT("number"),
        NT("complex"),
        NT("string"),
        NT("local_ref"),
        NT("db_ref"),
        NT("id_ref"),
        NT("sequence"),
        NT("table"),
    ),
    type="complex",
)

# --- boolean ---
rules["boolean"] = Diagram(
    Choice(0, T("true"), T("false")),
    type="simple",
)

# --- number ---
rules["number"] = Diagram(
    Choice(
        0,
        T("UINT"),
        T("REAL"),
        T("HEX"),
        T("BIN"),
        T("INFINITY"),
    ),
    type="complex",
)

# --- complex ---
rules["complex"] = Diagram(
    Sequence(
        T("("),
        NT("number"),
        T(","),
        NT("number"),
        T(")"),
    ),
    type="complex",
)

# --- string ---
rules["string"] = Diagram(
    Choice(
        0,
        T("NAME"),
        T("DOTTED_NAME"),
        T("DSS"),
        T("SQUOTED"),
        T("DQUOTED"),
        T("CATCHALL"),
    ),
    type="complex",
)

# --- local_ref ---
rules["local_ref"] = Diagram(
    Sequence(T("@local::"), NT("qualname")),
    type="simple",
)

# --- db_ref ---
rules["db_ref"] = Diagram(
    Sequence(T("@db::"), NT("qualname")),
    type="simple",
)

# --- id_ref ---
rules["id_ref"] = Diagram(
    Sequence(T("@id::"), T("DBID")),
    type="simple",
)

# --- sequence ---
rules["sequence"] = Diagram(
    Sequence(
        T("["),
        Optional(
            Sequence(
                NT("seq_item"),
                ZeroOrMore(
                    Sequence(T(","), NT("seq_item")),
                ),
            ),
        ),
        T("]"),
    ),
    type="complex",
)

# --- seq_item ---
rules["seq_item"] = Diagram(
    Choice(
        0,
        NT("value"),
        Sequence(T("@sequence::"), NT("qualname")),
    ),
    type="complex",
)

# --- table ---
rules["table"] = Diagram(
    Sequence(
        T("{"),
        ZeroOrMore(NT("table_entry")),
        T("}"),
    ),
    type="complex",
)

# --- table_entry ---
rules["table_entry"] = Diagram(
    Choice(
        0,
        Sequence(T("NAME"), NT("binding"), NT("value")),
        Sequence(T("NAME"), T(":"), T("@erase")),
        Sequence(T("@table::"), NT("qualname")),
    ),
    type="complex",
)


# ======================================================================
# Output
# ======================================================================

def write_individual_svgs(out_dir):
    """Write one standalone SVG file (with embedded CSS) per non-terminal."""
    os.makedirs(out_dir, exist_ok=True)
    for name, diagram in rules.items():
        path = os.path.join(out_dir, f"{name}.svg")
        with open(path, "w") as f:
            diagram.writeStandalone(f.write)
        print(f"  wrote {path}")


def svg_to_gif(svg_path, gif_path, scale=2):
    """Convert an SVG file to GIF via rsvg-convert (PNG) then magick."""
    # rsvg-convert → PNG (at higher DPI for crispness)
    png_data = subprocess.run(
        ["rsvg-convert", "--zoom", str(scale),
         "--background-color", "white", svg_path],
        capture_output=True, check=True,
    ).stdout
    # magick → GIF
    subprocess.run(
        ["magick", "png:-", gif_path],
        input=png_data, check=True,
    )


def write_individual_gifs(svg_dir, gif_dir):
    """Convert all SVGs in svg_dir to GIFs in gif_dir."""
    os.makedirs(gif_dir, exist_ok=True)
    for name in rules:
        svg_path = os.path.join(svg_dir, f"{name}.svg")
        gif_path = os.path.join(gif_dir, f"{name}.gif")
        svg_to_gif(svg_path, gif_path)
        print(f"  wrote {gif_path}")


def write_combined_html(path, image_format="gif"):
    """Write a single HTML page containing all diagrams."""
    img_dir = "railroad"  # relative path from the HTML file
    with open(path, "w") as f:
        f.write("<!DOCTYPE html>\n<html lang='en'>\n<head>\n")
        f.write("<meta charset='utf-8'/>\n")
        f.write("<title>FHiCL Grammar — Railroad Diagrams</title>\n")
        f.write("<style>\n")
        f.write("  body { font-family: 'Helvetica Neue', Helvetica, Arial, sans-serif;\n")
        f.write("         max-width: 960px; margin: 2em auto; padding: 0 1em;\n")
        f.write("         color: #333; }\n")
        f.write("  h1   { border-bottom: 2px solid #666; padding-bottom: 0.3em; }\n")
        f.write("  h2   { color: #555; margin-top: 2em; }\n")
        f.write("  .diagram { margin: 0.5em 0 1.5em 0; overflow-x: auto; }\n")
        f.write("  .diagram img { border: 1px solid #ddd; border-radius: 4px;\n")
        f.write("       background: #fcfcfc; max-width: 100%; height: auto; }\n")
        f.write("  footer { margin-top: 3em; font-size: 0.85em; color: #999;\n")
        f.write("           border-top: 1px solid #ddd; padding-top: 0.5em; }\n")
        f.write("</style>\n")
        f.write("</head>\n<body>\n")
        f.write("<h1>FHiCL Grammar &mdash; Railroad Diagrams</h1>\n")
        f.write("<p>These diagrams summarize the syntax described by ")
        f.write("<code>fhicl_grammar.ebnf</code>; they omit semantic actions ")
        f.write("and scanner details. In particular, Flex may return a dotted ")
        f.write("identifier as one <code>DOTTED_NAME</code> token, equivalent ")
        f.write("to its <code>NAME \".\" NAME</code> components in a qualified ")
        f.write("name and also accepted as a string value. See ")
        f.write("<code>fhicl_scanner.ll</code> for tokenization.</p>\n")

        # Table of contents
        f.write("<h2>Contents</h2>\n<ul>\n")
        for name in rules:
            f.write(f'  <li><a href="#{name}">{name}</a></li>\n')
        f.write("</ul>\n")

        # Diagrams — use <img> tags referencing GIF files
        for name in rules:
            f.write(f'<h2 id="{name}">{name}</h2>\n')
            f.write('<div class="diagram">\n')
            f.write(f'  <img src="{img_dir}/{name}.{image_format}" '
                    f'alt="Railroad diagram for {name}"/>\n')
            f.write("</div>\n")

        f.write("<footer>Generated by <code>doc/generate_railroad.py</code> ")
        f.write("using the <code>railroad-diagrams</code> Python library.</footer>\n")
        f.write("</body>\n</html>\n")
    print(f"  wrote {path}")


def main():
    # Determine repo root (script lives in doc/)
    script_dir = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.dirname(script_dir)
    doc_dir = os.path.join(repo_root, "doc")

    svg_dir = os.path.join(doc_dir, "railroad")

    print("Generating FHiCL railroad diagrams...")
    print("--- SVGs ---")
    write_individual_svgs(svg_dir)
    print("--- GIFs ---")
    write_individual_gifs(svg_dir, svg_dir)
    print("--- HTML ---")
    write_combined_html(os.path.join(doc_dir, "fhicl_railroad.html"), image_format="gif")
    print("Done.")


if __name__ == "__main__":
    main()

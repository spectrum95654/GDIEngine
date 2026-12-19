# GDIEngine 0.9.19

- Glyph::NightLight / Leaf appended; previous IDs unchanged. Basic 24-unit geometry, normal stroke policy and rounded ends; no per-icon pen override.
- WindowHeader::set_right_text(text, logical_width=0) copies text. Positive width reserves logical pixels, with local invalidation when content changes. Empty text removes slot. Central status and caption buttons remain independent; optional right text is omitted on narrow windows. No timer in engine.
- Native catalog and geometry tests extend coverage; MSVC and pixel audit pending.

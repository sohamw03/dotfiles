# Windows 11 reference

The supplied reference is a raw 1920×1080 Windows 11 desktop screenshot with the
Start menu open at 100% scaling.

Observed target properties:

- UI family: Segoe UI Variable, using its Small optical-size design.
- Primary UI text: approximately 12 CSS px / 9 pt, regular 400.
- Section headings: approximately 14 px, semibold 600.
- Small labels: approximately 11–12 px, regular 400.
- Rasterization: native font hinting with restrained ClearType contrast.
- Geometry: short advances and small counters; no macOS-style light strokes.
- Background: opaque dark Start-menu surface.
- DirectWrite's monitor rendering parameters include ClearType level, enhanced
  contrast, gamma, and rendering mode; the approximation therefore enhances
  rendered coverage after hinting rather than synthetically bolding every face.
- The comparison browser is kept at exact device scale `1.0`; a fractional
  scale softens small Times New Roman stems in the Linux browser backend.

The screenshot is used only as a visual target. The lab does not redistribute it;
PNG/JPEG files placed in this directory are ignored by git.

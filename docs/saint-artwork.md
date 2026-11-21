# Saints and original artwork — 18 November 2026

## Current addition

The Benedict of Nursia profile now includes Sano di Pietro's *Saint Benedict*,
about 1470, Birmingham Museum of Art accession 1961.91. The original 857×2400 JPEG
is retained unchanged, with SHA-256, exact download URL, credit and review date in
`content/saint-artwork.json`. It depicts the saint centuries after his lifetime;
the UI explicitly identifies it as devotional art, not a portrait made from life.

The museum's [collection record](https://www.artsbma.org/collection/saint-benedict/)
provides the image through its Open Content download action. Its
[collections access policy](https://www.artsbma.org/collection-resources/collections-access-policy/)
permits free commercial/non-commercial reuse of Open Content images without a
permission request. The supplied institutional credit is preserved. This is
recorded as Birmingham Open Content, not relabeled as a CC0 license.

Commons file records for Benedict and Thomas Aquinas were reviewed, but their
download endpoint still returned 429. No substitute bytes were accepted against
those records. Benedict's museum download is a separately reviewed source with
its own pinned checksum. The Met collection API queried during research returned
410 and supplied no artwork. These failed candidates are not bundled assets.

## Interaction

Open a saint's profile, then choose the complete-artwork action. A dedicated
viewer preserves the full image's proportions and keeps zoom/fit controls fixed.
Users can zoom up to 5× and pan by touch/mouse or arrow keys. Ctrl+0 restores the
whole work. Attribution stays visible; a separate information sheet contains the
complete explanatory note and rights statement, so long credits do not consume
the painting viewport on a small screen. Source and rights links require an
explicit user action. The viewer has loading/error states and an accessible
description of the subject. The same viewer works for the existing artwork.

No generated portrait is substituted for an unlicensed or unavailable image.
The collection still contains ten profiles. Four have cleared artwork; six retain
explicit typographic monograms. This is not a complete database of saints.

## Reproducibility and checks

`python scripts/fetch_saint_artwork.py` fetches missing pinned museum files and
rejects any checksum/size mismatch, including an invalid cached file. Add
`--verify-only` to prohibit network access. Existing files are not overwritten on
verification failure. The packaging script includes the new rights manifest.

Community tests check actual bundled file hashes, image dimensions and successful
decoding, as well as source/rights records and localized image metadata. The GUI
scenario exercises the profile and full-art viewer at 620×540, whole-image fitting,
zoom, arrow-key panning, Ctrl+0, and the separate attribution sheet. Passing
results and final captures must be recorded after the current build; a written
test is not itself evidence that the interaction passed.

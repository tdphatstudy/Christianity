# Guided Rosary — 18 November 2026

## Update 29 November: Vietnamese wording and read-along

The Vietnamese interface now shows Vietnamese prayer words (`bodyVi` in
`content/rosary.json`), copied from "Kinh đọc thường ngày" of the Vietnamese
Catholic Community in Sydney; the user approved adding them with the source. The
URL, retrieval date and corrections are recorded in `sources.vietnamese`. One
apparent typo ("lòng chương xót") is recorded as "lòng thương xót". **The wording
still awaits review by a person with pastoral authority**, and community variants
differ. The Fatima prayer appears as an optional addition after each decade's Glory
Be, without changing the 74-step sequence. The 1888 source-book button appears only
with English text.

"Đọc cùng tôi" says the shown prayer, advances, prepares the next one and stops
when the user leaves the page. Statements below that no Vietnamese prayer text is
supplied, or that nothing advances prayers, describe the 18 November version; the
guide still never advances unless read-along is switched on.

## User task

Choose a mystery set, pray at a personal pace, move through each prayer and return
to the same place after closing Lumen. The guide works offline. It records the
current step, not a prayer score, streak, account or spiritual assessment.

The four sets contain twenty mysteries. A five-decade sequence contains the Sign
of the Cross, Apostles' Creed, Our Father, three Hail Marys and Glory Be; then five
cycles of a mystery announcement/reflection, Our Father, ten Hail Marys and Glory
Be; then Hail Holy Queen with its response and the Sign of the Cross. Optional
invocations and concluding collects are left to the user's community prayer book,
with that distinction displayed in the guide. No timer advances prayers for a user.

The weekday recommendation follows the flexible convention described by the
[Vatican Rosary guide](https://www.vatican.va/special/rosary/documents/misteri_en.html).
It is used only when no valid selection has been saved. Users may choose any set;
seasonal/local adaptations and diocesan calendars are not calculated. The structure
was checked against [USCCB's guide](https://www.usccb.org/how-to-pray-the-rosary).

## Content and language

`content/rosary.json` contains original EN/VI navigation labels and brief reflection
prompts, twenty Scripture references, and traditional English prayer transcriptions
from the bundled *A Manual of Prayers for the Use of the Catholic Laity* (1888),
PDF pages 45–48 and 91–92. Spacing and line breaks are normalized. Source PDF hash
and rights statement are recorded in the content file and book catalog. The source
record identifies public-domain status in the United States; other jurisdictions
still require review before distribution. The historical book is not presented as
a currently approved liturgical edition.

This guide currently supplies prayer words in English. The Vietnamese interface
identifies the prayer language explicitly; Vietnamese reflection prompts are
original editorial guidance, not approved Vietnamese prayer translations. Users
may recite their community's wording while using the counter. Do not advertise
the guide as a complete approved Vietnamese Rosary prayer book.

Mystery references are pointers, not copied Scripture translations. The Assumption
reference is explicitly thematic and the Coronation reference symbolic, rather
than implying the Bible narrates those events as historical accounts.

## Architecture and persistence

`RosaryController` owns a fixed sequence version and stable set IDs. `RosaryPage`
owns presentation. Position 0 is the opening sign; 7–71 are five 13-step decades;
72 is Hail Holy Queen; 73 the final sign; 74 is the completed state. Back/next are
bounded; jump-to-decade is explicit; restart requires confirmation in the UI.
Changing a set preserves each other set's position. Labels fall back to English.

QSettings keys `rosary/set-v1` and `rosary/step-v1/{joyful,luminous,sorrowful,glorious}`
are synced after movement. Invalid local offsets fall back to the opening step.
These keys are included in full-library backup with typed/ranged validation.
Future sequence changes must migrate offsets or introduce a new version; do not
silently insert steps into version 1. No historical session log is maintained.

## Acceptance checks

`rosary_test` checks seven weekday suggestions, four sets/twenty mysteries, the
complete sequence (exactly fifty decade Hail Marys), end/back boundaries, separate
set persistence across reconstruction, damaged preferences, and backup preference
round trips/rejection. The application GUI scenario exercises 620×540 with enlarged
Vietnamese text, actual next/reset buttons, Space activation, keyboard set selection
and leave/reopen behavior. Current logs and visual review results must be recorded
after the build; the existence of these tests alone is not a passing claim.

Remaining work includes approved Vietnamese prayer text, editorial/pastoral review,
observed usability and screen-reader tasks, optional community variants and broader
guided devotions. This feature does not complete the broader production goal.

## Observed Windows verification

The eight-group CTest run passed in 170.03 seconds (`ctest-rosary.log`). The Rosary
group passed five functional cases plus lifecycle setup/cleanup, including exactly
fifty decade Hail Marys and persistence. The full backup group passed 24 cases,
with its previously documented restricted-junction-creation skip.

Visual review found that the original narrow layout pushed the prayer below the
fold. It was replaced with a fixed mystery selector and back/next/reset controls
above an independent reading viewport. The affected GUI group then passed again
in 32.19 seconds (`ctest-rosary-fixed-controls.log`), proving the controls stay in
place while prayer text scrolls, new steps return to the text's beginning, source
links receive keyboard focus and open the correct source PDF page 46. The reset
dialog's cancel/confirm paths and keyboard set selection are exercised at 620×540
with enlarged Vietnamese UI text. `rosary-narrow-vi.png` and
`rosary-source-prayer.png` were inspected. These are Qt-owned offscreen tasks,
not user interviews or a full accessibility audit.

The first native portable capture exposed an initially blank combo selection
despite loaded prayer data. Selection now synchronizes after model/count readiness;
the GUI suite checks initial index and display text before any manual selection.
The final affected Rosary/GUI rerun passed in 36.44 seconds (GUI 32.28 seconds).
Portable tests passed all eight lifecycle/functional cases with no skips in
1.14 seconds using Windows-only PATH. The final native dark Vietnamese capture
exited 0, logged no QML errors and was visually inspected with the selected set
displayed correctly (`rosary-native-portable.png`).

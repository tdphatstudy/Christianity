# Product research — 2026-11-14

## Evidence and limits

- [Hallow's app overview](https://help.hallow.com/en/articles/9650908-overview-of-the-mobile-app) shows prayer, Bible, and community as major areas. Its navigation is evidence of a current product pattern, not proof of demand among our users.
- [Universalis](https://universalis.com/app/) combines daily readings, hours, rosary, and spiritual reading; its apps can provide offline access. This supports a daily entry point and coherent reading flows.
- [YouVersion support](https://help.youversion.com/l/en/category/300bbxr7c4-bible-android) documents reader settings, offline downloads, highlights, notes, and search. These are useful reference interactions, without implying permission to copy Bible text.
- [A Vietnamese Catholic Bible app](https://giesumaria.net/PageContent?t=1) refers to the Vietnamese liturgical Bible translation, daily reflections, and Mass times. This is a local market reference, not a content license.
- [Vatican legal notes](https://www.vatican.va/content/vatican/en/legal-notes.html) restrict reproduction of portal material without written authorization. Links and citations do not imply redistribution rights.

No user interviews have been conducted. Personas and priorities below are hypotheses to validate with interviews and usability sessions.

## Personas and jobs

| Hypothetical user | Main job | Design implication |
|---|---|---|
| Daily practitioner | Find a short prayer and continue reading | Today and Continue reading should require one click |
| New or returning Catholic | Understand practices without jargon | Clear introductory lessons, source links, gentle language |
| Deep reader | Search, compare, annotate | Reading focus, fast search, durable notes |
| Older reader | Read comfortably and navigate reliably | Large type, strong contrast, keyboard access |
| Family/group guide | Find a short text to share or discuss | Topics, saved items, export in later versions |

## Prioritization matrix

Scores: 1 low, 5 high. Effort and rights risk are costs. They are estimates for planning, not measured user demand.

| Capability | Value | Frequency | Desktop fit | Offline fit | Effort | Rights risk | Decision |
|---|---:|---:|---:|---:|---:|---:|---|
| Prayer library and focused reader | 5 | 5 | 5 | 5 | 2 | 3 | MVP with original/licensed text |
| Highlight, note, bookmark, search | 5 | 4 | 5 | 5 | 3 | 1 | MVP |
| Introductory learning | 4 | 3 | 5 | 5 | 2 | 2 | MVP with original summaries |
| Rosary guide | 4 | 4 | 4 | 5 | 2 | 3 | Intro in MVP; full text after review |
| Music/audio | 4 | 3 | 4 | 3 | 4 | 5 | Player shell; catalog after rights clearance |
| Bible and daily Mass readings | 5 | 5 | 5 | 5 | 4 | 5 | Backlog until editions and rights secured |
| Liturgical calendar and saints | 4 | 4 | 4 | 4 | 5 | 4 | Backlog, locality rules required |
| Novenas and reminders | 3 | 3 | 3 | 5 | 3 | 3 | Backlog |
| Parish tools and Mass times | 3 | 2 | 2 | 1 | 5 | 3 | Backlog |

## Navigation

```text
Today ── featured prayer, continue reading
Prayer ── topic list ── reader ── highlight/note
Learn ── introductory topic ── reader
Music ── licensed catalog ── local player (catalog pending)
My library ── saved material, highlights, backup
Settings ── UI language, content language, theme, reading settings
```

## Content rights register

| Content | Status | Action |
|---|---|---|
| Starter prayer and learning text in this repository | Original editorial text | Review for theological accuracy before release |
| Scripture translations and official liturgical texts | No redistribution permission established | Do not package; seek written license and appropriate ecclesial review |
| Vatican pages linked as references | Link only | Do not reproduce text or media without authorization |
| Musical compositions | No rights established | Verify composition rights separately |
| Musical recordings | No rights established | Verify master recording rights separately; no tracks bundled |

For each future content pack record source URL, owner, written license, territory, allowed media/offline use, language, version, and checksum before release. A free listening experience does not make a recording free to redistribute.

## Validation next

Interview at least two people in each persona group, including Vietnamese and non-Vietnamese users. Observe a daily prayer, highlight, and reopen task. Test translated UI at 125–200% scaling and with keyboard only. Re-rank the matrix using observed task frequency and pain points.

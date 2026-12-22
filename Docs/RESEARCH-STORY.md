# Living Starfield: the story layer of the site generator (research and design)

Research and design pass, 2026-12-22. No mod code. Game: Starfield.exe 1.16.244.0 and the plugins of five installed Bethesda games, read on disk. Nothing here was seen running.

**What marth asked for (2026-12-22):** "If it's possible to draw from all stories told in all Bethesda games and recognize a pattern to create an algorithm and write the environmental storytelling as well as log entries in the correct Starfield universe and voice to tell the stories. It's worth investing significant resources in." Quality bar: one of the most important parts of the mods, ideally better than vanilla. No option is dropped for effort; options are listed with effort and what they buy, ranked by quality and stability, and marth decides (section 7.3, decisions S1 to S22).

**Later requirements from marth, all covered here:**
- The story must fit the site's **current living state**: no calm occupants among unexplained fresh bodies (sections 4.4, 4.5, 4.10, 4.11).
- Live storytelling (poses, scenes, events) is designed in tiers with effort and quality each (section 4.10).
- A site's story **evolves** when the site changes hands or its condition changes: chapters, fading, what is stored (section 4.14).
- **Continuity:** those who lose a site are most likely dead; only the same faction, on recapture, brings people who knew them; survivors are rare; relatives are unlikely among soldiers and outlaws and commoner among civilians (section 4.14, rules 1 to 10).
- **Civilian settlement follows peace** (`DESIGN.md` Phase 5a): civilians are protected or evacuated, not slaughtered; raids on them are rare and answered (section 4.6, rules W1 to W5).
- **No pre-written stories:** every story emerges from the site's simulated history, told with building blocks written offline; the first chapter is seeded from the world state and the layout (**section 8, which is newer than sections 0 to 7 and wins where they disagree**).

**Hard rule on originality.** Nothing from any Bethesda game ships, Starfield included. Only structure and craft were taken. This document names game records by editor id and quotes at most a few words. The extracted texts stay in `_local/research-tools/story/corpus/` (git-ignored). The document itself and the six writing samples were run through the originality gate of section 5.4.

Claim marks:
- **READ**: seen in the disassembly of this exe (RVA, address-library id), or in its strings, RTTI names or Papyrus script string tables.
- **DATA**: read or counted from plugin records, string tables and archives of the installed games.
- **CODED**: judged by a reader with a written rubric (11 Opus readers, 629 site packs, 937 stories). Agreement figures are in section 1.2. These are judgements, not measurements.
- **INFERRED**: not proven. Each one that matters has a probe (section 6.6).

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600, any GPL code, any wiki text. Scripts: `_local/research-tools/story/` (list in appendix A). Samples for marth's blind comparison: `_local/research-tools/story/samples.md` (a written set, from before the ruling of section 8). Two examples worked under the revised method: `_local/story-examples/A/story1.md` and `story2.md`.

Background: `PLAN-PROCGEN.md` (module slots 3.2, content classes 4.5, story chains 4.6, concept pass 4.8, distance V9 4.9, `SITS` and takeovers 5.5, load-edge reasons 12.9, Lite 13).

---

## 0. What this pass settled

1. **There is a pattern, and it is small enough to be an algorithm (CODED, DATA).** A Bethesda site story is 3 to 4 texts, about 270 words and 3 beats (medians over 937 stories). Half have two or more voices. Three quarters put a reveal in a text. Where a story's texts lie at several depths, the reveal is the deepest text in 46% of cases (35% by chance) and the last written in 40% (22% by chance): a lean, not a law (corrected, see 8.8).
2. **What separates the best stories from the flat ones is specific (CODED).** Best: four or more beats, a detail that returns changed (callback), a reader who knows more than the writer, a voice that changes as things go wrong, and a room that finishes what the text began (body, stash, locked door, creature). Flat: one text, no reveal, no tie to the room, a document described instead of shown. Section 2.9 has the numbers and example records.
3. **Starfield is the weakest of the five games at site stories, which makes "better than vanilla" measurable (CODED, DATA).** 22% of its text-bearing sites have no story; 51% of the texts in those sites belong to no story; its bodies are staged with props less than half as often as in the other four games (18% against 39 to 49%). Its best work is in the hand-made derelict ship encounters (`SE_KT*`, `SE_JM*`, `SE_AG*`). Targets are in section 2.10.
4. **Vanilla Starfield already has three procedural story systems (DATA, READ, CODED).** Generic derelict ships, whose texts are picked by conditions and filled with 41 sentence fragments; ten authored story sets dropped into civilian outposts (`OE_Civilians_Story_*`); and the `LocStory*` slot system (50 marker types, filled by quests or left as placeholders). The authored sets are good, the assembled ships are flat, and none of the three knows who holds the site or what state it is in. Section 6.3.
5. **The engine can show different text on each placed slate, book and terminal (READ).** One function (0x54E640, id 45598) replaces tags in the text of the data slate menu, the book menu and the terminal menu, from data stored on the reference (`ExtraTextDisplayData`). That gives three ways to deliver text, from zero engine risk to one native hook (section 6.4).
6. **Consistency with the living site is solved by construction, then checked (design).** Every story element belongs to a chapter in time; each later holder takes a stated stance to it (unaware, ignored, looted, cleared, sealed, repurposed, honoured, feared, exploited, cause, investigating); props, notes and live behaviour are derived from that one model. A corpse rule says when a body may lie among the living. Twenty-four machine checks back it up, and fifteen more for chapters (4.11, 4.14).
7. **A site's story is an accumulating history (design, marth's requirement).** Each takeover and each condition change opens a chapter; older chapters fade to traces; consequences carry over. People do not: those who lose a site are dead, a survivor is the rare exception, and only the same faction on recapture brings people who knew them, by comradeship among soldiers and outlaws and by family among civilians. Stored: chapter records of 50 to 70 bytes in an append-only side file and 8 to 10 bytes a site in each save, never text (4.14).
8. **Superseded by section 8 (marth ruled out pre-written stories).** Earlier recommendation: **Text: write it offline, as whole story sets with variation points, through a gated pipeline.** Vanilla's own two procedural systems show why: its ten whole authored sets for civilian outposts are marked 3.75 on average, its derelict ships, assembled from conditions and fragments, 3.0 (CODED, 6.3). No model runs in the game. Options and ranking in section 5.
9. **The originality gate exists and is calibrated (DATA).** An index of every word 4-gram to 10-gram in 5.9 million words of the five games. Unrelated Bethesda games share almost no run of 8 words or more with each other, so the gate is: no shared run of 8 words or more, 5-gram share at or below 8%. The six samples pass (5.4).
10. **Vanilla writes on walls letter by letter (DATA).** A full A to Z set of Crimson Fleet graffiti decals exists in red and white; about 260 distinct wall words and phrases in the game are built from them. The generator can therefore write any short word on a wall of any site without a new asset (2.7, 4.8).
11. **World rules decide which stories may be told where (marth's rulings, `DESIGN.md` Phase 5a).** Civilians settle only where there is peace, and are protected or evacuated when it ends, so civilian sites tell of daily life, family, evacuation and the rare raid repelled. A massacre of civilians needs a cause from a short list and stays under a quota. Militant sites tell of comrades and commanders (4.6, 4.14).
12. **Live storytelling comes in five tiers (design).** From still life (props and texts that fit the state) through occupants placed and posed by the story, triggered events, overheard vanilla talk, to new voiced lines. Vanilla gives poses, generic lines, captive and ambush scripts, and an eavesdrop template; it gives no general talk for pirates, Spacers or Va'ruun (4.10).

---

## 1. Corpus

### 1.1 What was read (DATA)

| | Fallout 3 GOTY | Fallout New Vegas | Skyrim SE | Fallout 4 | Starfield |
|---|---|---|---|---|---|
| Plugins | base + 5 DLC | base + 4 DLC + 5 packs | base, Update, 3 DLC | base + 6 DLC | base, Shattered Space, Constellation, Old Mars, 8 `SFBGS*` |
| Base forms | 47,573 | 79,034 | 110,345 | 176,274 | 430,601 |
| Placed references | 747,106 | 427,090 | 871,977 | 1,789,928 | 5,171,490 |
| Text records, all kinds | 4,017 | 4,684 | 1,982 | 7,138 | 8,101 |
| Notes, slates, journals | 805 | 905 | 481 | 323 | 911 |
| Books and magazines | 28 | 27 | 561 | 147 | 270 |
| Terminal entries (and menu headers) | 1,770 (484) | 1,350 (515) | none | 3,358 (1,069) | 3,088 (974) |
| Audio logs with transcript | 127 | 50 | none | 210 | 187 |
| Text holotapes | 108 | 261 | none | 34 | none |
| Messages (`MESG`) | 672 | 1,567 | 940 | 1,989 | 2,671 |
| Words in unique story-bearing texts | 95,070 | 117,493 | 417,354 | 200,574 | 245,421 |
| Dialogue topics | 7,114 | 11,989 | 17,708 | 42,923 | 80,847 |
| Sites with at least one placed story text | 133 | 121 | 112 | 225 | 196 |
| Dead actors placed | 662 | 526 | 1,504 | 1,542 | 3,272 |
| Human body tableaux (bodies within 2.5 m) | 1,870 | 932 | 2,324 | 3,986 | 2,890 |
| Staged tableaux (2+ bodies, or 2+ kinds of prop besides blood) | 781 (42%) | 361 (39%) | 1,145 (49%) | 1,638 (41%) | 517 (18%) |
| Cells with a staged tableau | 375 | 224 | 468 | 766 | 237 |
| Reading packs (sites with enough text for a story) | 79 | 59 | 86 | 178 | 227 |
| Stories hand-coded | 122 | 113 | 114 | 299 | 289 |

Starfield's live material, counted separately: 2,594 quests, 87,011 dialogue topics, 162,028 lines, 9,673 scenes (4.10).

The index for the originality gate also takes in all dialogue: about 5.9 million words (Starfield 2.26 million, Fallout 4 1.35 million, Skyrim 1.0 million, Fallout 3 and New Vegas about 0.6 million each).

### 1.2 Method

- **Extraction.** Own readers for plugins, string tables and both archive formats (`esmlib.py`, `arc.py`). Text comes from `BOOK`, `NOTE`, `TERM` and terminal menus, `MESG`, and for audio logs from the lines of the scene the record points to. In Starfield a slate is a `BOOK`; an audio log is a `BOOK` of type 3 whose scene lines are the only text (187 logs, median 7 lines and 121 words; none has a page text).
- **Placement.** Each text is traced to where the player finds it: lying loose, in a container, on a corpse, or on a terminal (`c_refs.py`, `d_sites.py`). A site is an interior cell or one exterior location. Depth is the straight-line distance from the entrance as a share of the site's extent; it is a stand-in for walking distance, not a path length.
- **Bodies and props.** Dead actors and skeleton forms are clustered within 2.5 m; props within 1.6 m are counted in 27 categories (`g_tableau.py`, `g_tab2.py`). Animal remains are filtered out by name.
- **Reading packs.** For every site with enough text (two or more texts and 150 words; Skyrim one text and 60 words), one file with the texts in discovery order and their positions, bodies and boss markers (`f_packs.py`). Developer and holding cells are excluded. 629 packs, about 600,000 words.
- **Hand-coding.** Eleven Opus readers coded every pack against a written rubric (`corpus/packs/RUBRIC.md`): the stories in the pack, and for each its archetype (24 values), narrators, roles, beats (12 values), chain form, order against the walk, reveal type and place, payoff, ending, age, tone, 23 techniques, tie to the room (0 to 3), hooks, and a quality mark 1 to 5 with one sentence of reason. Readers were told not to copy game text. Result: 937 stories.
- **Agreement.** Twelve packs were coded by several readers (78 reader pairs, 69 matched stories). Same primary archetype 81% (91% counting the secondary); reveal type 86%; chain form 84%; ending 91%; quality identical 75% and within one mark 100%; tie to the room identical 67% and within one 100%; beats and techniques overlap 70% (Jaccard). Good enough for shares and rankings; not for fine differences.
- **Starfield voice.** Counted over 2,713 unique documents and 172,251 dialogue lines (`v_stats.py`, `v_lex.py`); read closely in samples by faction (`v_read.py`).
- **Engine.** Disassembly with the project's `wl/py/sf.py` toolkit; Papyrus script string tables read for names only (`pex.py`).

### 1.3 Gaps

- Fallout 76, Oblivion, Morrowind and the Creation Club content are not in the corpus (not installed). The five games read are the ones whose site storytelling Starfield inherits most directly.
- Outdoor texts have no depth value. "Order against the walk" and "reveal place" are therefore stated only for the 318 multi-spot stories whose texts all have positions.
- Depth is straight-line, not walked. The layout generator's own walk graph will be exact; the corpus figure is a guide.
- Long texts are cut at 420 words in the packs; 22 stories (2%) were judged on shortened text.
- Quality marks carry a halo: the reader who marked a story also listed its techniques. Section 2.9 reads them as "what good stories have in common", not as proven causes.
- New Vegas places only 10% of its notes in the world (most are handed over by quests). Its placement figures rest on few texts.
- Starfield boss markers are named differently from Fallout 4's and Skyrim's; "text near the boss" is unreliable for Starfield and is not used.
- The Fallout 3 reader's written summary was lost to a usage limit; its coded data is complete and is in every table.

---

## 2. Pattern analysis

### 2.1 How much text a site holds (DATA)

Sites with at least one placed story text, developer cells excluded.

| | Fallout 3 | New Vegas | Skyrim | Fallout 4 | Starfield |
|---|---|---|---|---|---|
| Texts per site: median / upper quarter / top tenth | 4 / 8 / 16 | 2 / 5 / 15 | 1 / 3 / 6 | 5 / 10 / 23 | 7 / 14 / 29 |
| Sites with exactly one text | 36% | 43% | 55% | 24% | 12% |
| Words per site: median / top tenth | 207 / 1,192 | 184 / 1,168 | 151 / 742 | 309 / 1,608 | 689 / 2,700 |
| Terminals per site (mean) | 1.5 | 1.6 | none | 1.9 | 1.7 |
| Loose text spots per site (mean) | 1.1 | 1.3 | 2.3 | 1.3 | 6.9 |
| Found on a terminal / lying loose / in a container / on a corpse | 58 / 26 / 9 / 7.5% | 55 / 30 / 12 / 3% | 0 / 90 / 5.5 / 4.3% | 58 / 36 / 3 / 3% | 20 / 77 / 0.5 / 2.8% |
| Share of the site's texts in each quarter of depth, entrance first | 11 / 23 / 33 / 33% | 12 / 23 / 31 / 34% | 12 / 21 / 27 / 40% | 10 / 27 / 30 / 32% | 18 / 26 / 30 / 26% |
| Texts within 3 m of a corpse | 9.2% | 5.2% | 15.4% | 5.7% | 10.0% |

Reading: Fallout tells its stories on terminals; Starfield scatters slates (77% loose, 6.9 spots a site). The entrance quarter is always the thinnest. Starfield carries the most words per site and, as 2.2 shows, the least story per word.

### 2.2 Size and shape of one story (CODED)

| | Fallout 3 | New Vegas | Skyrim | Fallout 4 | Starfield | All |
|---|---|---|---|---|---|---|
| Texts per story: median / mean / top tenth | 4 / 4.7 / 10 | 3 / 3.8 / 8 | 1 / 1.8 / 4 | 4 / 5.1 / 11 | 4 / 5.1 / 10 | 3 / 4.5 / 10 |
| Stories told in a single text | 28% | 24% | 67% | 21% | 20% | 28% |
| Words per story: median / top tenth | 259 / 779 | 224 / 633 | 175 / 586 | 280 / 1,018 | 332 / 983 | 268 / 885 |
| One voice / two / three or more | 54 / 28 / 18% | 52 / 22 / 26% | 75 / 18 / 7% | 43 / 29 / 28% | 36 / 28 / 36% | 47 / 26 / 26% |
| Beats per story: median / mean / top tenth | 3 / 3.5 / 6 | 3 / 3.3 / 5 | 3 / 3.1 / 5 | 3 / 3.5 / 6 | 3 / 3.4 / 6 | 3 / 3.4 / 6 |
| Sites (packs) with no story at all | 16% | 0% | 2% | 5% | 22% | 12% |
| Texts in the pack that belong to no story | 41% | 30% | 9% | 37% | 51% | 42% |
| Sites whose best story is marked 4 or 5 | 68% | 63% | 68% | 80% | 62% | |
| Mean mark | 3.54 | 3.52 | 3.48 | 3.73 | 3.45 | 3.56 |

A site has one story as a rule (median 1, top tenth 3).

### 2.3 Archetypes (CODED)

| Archetype | Stories | All | FO3 | FNV | Skyrim | FO4 | Starfield | Mean mark | Marked 4 or 5 |
|---|---|---|---|---|---|---|---|---|---|
| workplace (ordinary work, quarrels, memos) | 161 | 17% | 16% | 20% | 7% | 18% | 19% | 3.33 | 37% |
| family_love | 84 | 9% | 11% | 8% | 13% | 5% | 11% | 3.58 | 55% |
| experiment | 80 | 9% | 16% | 8% | 4% | 8% | 8% | 3.88 | 68% |
| crime | 75 | 8% | 5% | 7% | 10% | 12% | 5% | 3.52 | 51% |
| coverup | 53 | 6% | 2% | 8% | 0% | 9% | 5% | 3.47 | 49% |
| gang_ops (outlaw business as usual) | 48 | 5% | 3% | 1% | 5% | 7% | 6% | 3.15 | 31% |
| expedition | 38 | 4% | 7% | 3% | 12% | 1% | 3% | 3.50 | 55% |
| slow_doom (cut off, running out) | 35 | 4% | 2% | 5% | 4% | 4% | 4% | 3.91 | 71% |
| betrayal | 34 | 4% | 2% | 6% | 2% | 4% | 4% | 4.12 | 85% |
| mad_descent (the writer goes under) | 32 | 3% | 2% | 7% | 8% | 4% | 0% | 4.31 | 91% |
| machine (a system does harm) | 31 | 3% | 5% | 4% | 1% | 4% | 3% | 3.71 | 65% |
| heist_stash | 31 | 3% | 3% | 1% | 5% | 3% | 3% | 3.55 | 45% |
| military_ops | 28 | 3% | 5% | 4% | 4% | 3% | 2% | 3.25 | 39% |
| prisoner | 26 | 3% | 2% | 4% | 2% | 3% | 3% | 3.65 | 58% |
| quest_support (exists to hand over a lead) | 24 | 3% | 3% | 3% | 3% | 2% | 2% | 2.67 | 12% |
| cult | 20 | 2% | 2% | 1% | 3% | 2% | 3% | 3.70 | 60% |
| lore | 18 | 2% | 2% | 3% | 2% | 1% | 3% | 3.06 | 22% |
| survivor | 18 | 2% | 2% | 4% | 2% | 1% | 2% | 3.89 | 67% |
| despair | 18 | 2% | 1% | 0% | 3% | 2% | 2% | 3.50 | 56% |
| takeover (a place changes hands) | 14 | 1% | 0% | 1% | 3% | 0% | 3% | 3.36 | 43% |
| last_stand | 14 | 1% | 2% | 0% | 1% | 2% | 1% | 3.79 | 71% |
| con | 12 | 1% | 1% | 2% | 1% | 1% | 1% | 3.75 | 58% |
| outbreak | 12 | 1% | 1% | 2% | 0% | 1% | 2% | 4.33 | 100% |
| supernatural | 12 | 1% | 2% | 0% | 4% | 1% | 1% | 3.58 | 67% |
| other | 19 | 2% | | | | | | 3.58 | 58% |

- The most common kinds are the weakest (workplace, gang business, lore, quest support). The strongest are rare (outbreak, the writer going under, betrayal, slow doom).
- **Starfield has no "writer goes under" story at all** (0 of 289), and uses the technique behind it, a voice that decays, in 1% of stories. It is the second-best-marked kind in the corpus. This is the clearest single gap.
- Kinds the readers added: **failed venture** (an enterprise folds without violence and its people leave; five Starfield sites fit, for example `SFBGS001_DazraChunksSlate_*`), **ignored warning** (the writer notes a danger and carries on; five in Skyrim), **moral slide** (reasonable steps downward; Fallout 4 `DN076_GabrielTerminal`), **life story**, and **a community decides its fate** by vote, game or rule (New Vegas `VVault11*`). All five go into the generator's list (4.6).
- "Takeover" as vanilla tells it is weak (mean 3.36, none marked 5): three status notes by three occupiers (Skyrim `dunFortSnowhawkNote*`). Our holder changes need a better form than vanilla offers; section 4.14 gives one.

### 2.4 Beats (CODED)

Share of stories containing each beat: ordinary life 52%, a decision 49%, an omen 42%, escalation 40%, conflict between people 32%, a loss 27%, a twist 24%, a last entry 22%, aftermath 18%, isolation 15%, desperation 11%, an offer 7%.

- **First beat:** ordinary life 48%, a decision 16%, an omen 13%, a loss 8%, conflict 7%.
- **Last beat:** a last entry 18%, aftermath 16%, a twist 12%, a decision 11%, escalation 10%.
- **Most common runs:** ordinary life then an omen; ordinary life then a quarrel; then escalation; then a twist or a last entry.

The standard arc, in one line: ordinary life, a sign or a quarrel, it gets worse, the writer stops or the reader learns the truth. The site then shows what the writer could not write.

### 2.5 The reveal, and where it lies (CODED, DATA)

| | Fallout 3 | New Vegas | Skyrim | Fallout 4 | Starfield | All |
|---|---|---|---|---|---|---|
| Reveal is: what happened / true nature / a fate / a hidden thing / who did it / none | 22 / 24 / 13 / 10 / 7 / 25% | 28 / 15 / 12 / 16 / 11 / 19% | 20 / 21 / 16 / 14 / 11 / 18% | 29 / 23 / 12 / 6 / 7 / 23% | 28 / 17 / 13 / 8 / 7 / 27% | 27 / 20 / 13 / 9 / 8 / 23% |
| Reveal carried by a text / by the scene alone / none | 72 / 3 / 25% | 79 / 3 / 19% | 68 / 15 / 18% | 72 / 5 / 23% | 67 / 6 / 27% | 71 / 6 / 23% |
| Depth of the reveal text (0 entrance, 1 far end), median | 0.61 | 0.62 | 0.75 | 0.68 | 0.59 | 0.64 |
| Reveal text in the first / middle / last third | 19 / 36 / 45% | 21 / 38 / 41% | 21 / 23 / 56% | 16 / 34 / 50% | 24 / 40 / 37% | 20 / 35 / 46% |
| Reveal text on a corpse / within 3 m of one | 7 / 9% | 6 / 10% | 8 / 21% | 4 / 8% | 4 / 16% | 5 / 12% |
| In stories of several texts: the reveal is the last written | 42% | 47% | 67% | 43% | 36% | 43% |
| ... the first written | 18% | 13% | 18% | 15% | 16% | 16% |
| ... the deepest in the site | 82% | 70% | 52% | 71% | 73% | 71% |

Order of writing against the order of the walk, for the 318 stories whose texts lie in several spots with known positions: mixed 43%, forward 24%, reverse 19%, all in one spot 13%. The correlation between time order and depth averages +0.29; it is strongly forward in 42% and strongly backward in 14%.

**The rule this gives the generator:** put the reveal deep; do not try to make the player read in the order of writing. Meeting the effect before the cause is normal, and readers marked reverse-order stories slightly higher (3.84 against 3.54).

- **Payoff** (what the place shows for the story; more than one may apply): nothing 49%, a staged scene 22%, a body 16%, a creature or boss 14%, a stash 13%, a locked thing 11%. Stories with no payoff are marked 3.33 against 3.79 for the rest.
- **Ending:** open 43%, still going on 26%, death 19%, changed 5%, left to the player 4%, success 3%, escape 1%. Stories almost never end well.
- **Age:** Fallout's stories are half ancient (before the war: 49 to 50%), which gives every dull memo a free irony. Starfield has no such gap: recent 48%, still going on 31%, old 15%, ancient 6%. Starfield stories must earn their irony inside the story.
- **Use to the player:** none 47%, a quest lead 26%, a warning 23%, a stash location 10%, a code 4%, a key location 3%. The key rules of `PLAN-PROCGEN.md` will make key and stash hints far more common in our sites than in vanilla; the craft examples are New Vegas `BMRaulJournalTerminal` (the door code is the last joke of the log) and Starfield `SFBGS001_VkaiZ03_AudioSlate01` to `06` (the hiding place follows from how the speaker's mind works).

### 2.6 Chain forms, and devices the rubric did not have (CODED)

Chain form: several voices on one matter 29% (Starfield 35%), one text 28% (Skyrim 67%), one voice in sequence 24%, scattered clues 12% (Starfield 16%), letter and answer 5%, layers from different times 2%.

The readers reported the same unlisted devices from different games. Each is a rule the generator can apply:

| Device | What it does | Example records |
|---|---|---|
| One note per body | Each corpse carries one person's view; a central log gives the cause | Starfield `SE_JM03_CultistNote01` to `04`, `SE_KT13_CreatureCoccoon_*`, `SE_KT08_*_Eulogy*` |
| Split mailboxes | A letter lies where its reader sat, so each desk holds half a quarrel | Fallout 4 `DN015_*SubTerminalMail`, `BoS_DN084_Terminal_MassFusion*` |
| Absent centre | The main figure never writes; other people's mail draws them | Starfield `LC102_Captain_Computer_Desktop_SubMenu01`, `CF04_LoveLetter_Slate01` |
| Split knowledge | Each writer lacks a fact another holds; only the reader has all | Fallout 4 `DN010_HolotapeMayor`, `DN010_HolotapeGuard`, `DN010_HolotapeMayorWife`; Starfield `RL036_DataSlate_*` |
| Wrong explanation | Writers blame pests, thieves or each other; the real cause sits in the gap | Skyrim `dunFrostflowAbyssJournal02`, `03`; New Vegas `V22*Terminal` |
| Newest first | A terminal lists the latest entry on top, so the effect is read before the cause | Fallout 4 `DLC06SecuritySubTerminal01` |
| The text stops, the room finishes | The last entry ends mid-matter and the scene completes it | Starfield `SE_SD07_Terminal_Menu`; New Vegas `SLTrashJournal03` |
| Form as voice | A report form, checklist or status line with one human aside; the form decays field by field | Starfield `SE_JM01_Terminal_Genesis`, `LC176_JailTerminal_SubMenu_01` |
| Style is the plot | Spelling, vocabulary or entry numbers change as the writer changes | Fallout 4 `DN020_StudentTerminalRustySub`, `DN131_SwanLog01` to `04`; Skyrim `DLC2HrodulfJournal` |
| The text explains a game object | The story is why this lock, code, trap or power cut exists | Starfield `SFBGS001LC05_TeleKey_Desktop`, `SFBGS00DDR005_Slate01` to `04` |
| Why this text survived | Failed deletion, secret recording, a note meant for the finder | Fallout 4 `DN076_WireTerminal`, `DLC04_Safari_MaintenanceTerminal` |
| The successor's entry | A rival, killer or new occupant writes the last entry on the old owner's terminal | Fallout 4 `DN109_TerminalClintSubLogs`, `DLC04_Safari_MaintenanceTerminal` |
| Question at the door | The entrance raises a question; the answer is deep inside | New Vegas `VVault11GeneralTerminal` then `VVault11Speech` |
| Papers before the boss | Private papers make the boss a person just before the fight | Skyrim `FFI01WyndeliusJournal`; Fallout 3 `LDJuryBossTerminal` |
| Linked by a number | A shared date, patient number or case number joins separate terminals | Fallout 4 `DN056_ExamRoomTerminalLogs` |
| The event is skipped | The decisive act falls between two texts and is never told | Fallout 4 `DN112_EugeneTerminal`, `DN112_MalcolmTerminal` |
| A phrase returns changed | A joke, name or number from the first text carries the last | Fallout 4 `ADV016_Holotape01` to `04`; Starfield `SE_AG01_FinalList` |
| A thread to another site | One story's letters lie at a second site | Fallout 4 `DN006_BossTerminal` and `DN040_LilysLetter01`; Starfield `SFBGS001_LC48Slate_TreasureHunt` and `SFBGS001_LC08_Treasure_Slate02` |
| Small theft as normal life | Stolen food and petty feuds set the ordinary tone before the turn | Starfield `SFBGS001_MalikGroatFarmTerminal_Messages` |

The successor's entry and the wrong explanation matter most for a site that changes hands: they are how a later holder can add to an earlier holder's story without knowing it (4.14).

### 2.7 Props (DATA)

**Body tableaux in the five games.** A tableau is a group of human bodies within 2.5 m; props are counted within 1.6 m.

| | Fallout 3 | New Vegas | Skyrim | Fallout 4 | Starfield |
|---|---|---|---|---|---|
| Tableaux | 1,870 | 932 | 2,324 | 3,986 | 2,890 |
| One body / two / three to five / six or more | 76 / 13 / 8 / 3% | 81 / 10 / 7 / 2% | 70 / 18 / 9 / 4% | 82 / 12 / 5 / 1% | 93 / 5 / 2 / 1% |
| With any prop besides blood | 41% | 43% | 64% | 56% | 28% |
| Staged (2+ bodies, or 2+ kinds of prop besides blood) | 42% | 39% | 49% | 41% | 18% |
| Rich (3+ kinds of prop besides blood) | 14% | 11% | 16% | 14% | 5% |
| Most common companions | blood 18%, food 14%, container 14%, weapon 13%, chems 8%, drink 6%, seat 6% | container 18%, blood 17%, food 13%, weapon 9%, luggage 7% | bones 35%, blood 18%, candles and shrine 13%, food 12%, weapon 10%, valuables 7%, text 6%, restraints 5% | container 17%, seat 15%, food 14%, chems 8%, drink 8%, blood 7%, restraints 4%, luggage 4% | blood 25%, seat 7%, container 6%, food 4%, valuables 4%, chems 4%, drink 4% |

Fallout 4 seats its dead (15% at a chair, 3% in a bath or toilet) and gives them a last meal, a drink, a toy. Skyrim adds candles, chains and graves. Starfield's dead mostly lie alone with a blood decal; 1,129 of its 2,890 tableaux are the generic encounter body (`REOverlayCorpse`). A body with two telling props is already above the vanilla Starfield norm.

**What Starfield provides for staging (vanilla base forms, used by reference).**

| Kind | Forms | Placed in vanilla |
|---|---|---|
| Corpses in three ages | `Loot_Corpse_<Role><M/F>_Fresh*`, `_Dusty`, `_Frozen` for scientist, worker, miner, spacer, Ecliptic, Crimson Fleet, marine, SysDef, Va'ruun, farmer; robot wrecks `Loot_Corpse_RobotModelA_*` | 103 forms, 689 placed. The tableau count finds 3,315 human bodies and skeletons in all; 1,140 of them are `REOverlayCorpse`, the generic body of planet encounters |
| Bones | `Skeleton_Human_Skull`, `_Ribcage`, `_Pelvis`, `_Arm*`, `_FullLeg`, `_Hand`, `_Jaw` (static); `MS_Skeleton_Human_FullBody` (movable) | about 275 |
| Body bags | `Bodybag01`, `02` | 176 |
| Blood | decals only: `proj_Decal_Bloodsplatter01` to `04`, `Bloodsmear`, dried variants | 1,766 / 793 / 829 |
| Damage marks | scorch, burn and scratch decals (`proj_Decal_*Scorching_*`, `proj_Decal_Burn*`, `proj_DecalScratches*`) | about 93,000 |
| Barricades, cages | `BarricadeGen_Wall*`, `CageGen_*`, `CreatureCage_*` | 7,391 / 1,815 |
| Wall writing | `Proj_DecalCrimsonFleetGraffiti_Letter_A` to `Z` (red), `Proj_DecalCrimsonFleetGraffitiWhite_Letter_A` to `Z`; scribbles `proj_Decal_GraffitiScribble*` | 2,310 + 560 letters; 519 scribbles |
| Flags and banners | `TornBanner_Crimson_01_cloth`, `SFBGS001_Banner03_cloth_Zealot`, `AK_Banner_*` | |
| Remembrance | candle sets `SFBGS001_PI_CandleSet_*` (746), `AK_Memorial_Brick_*` (206), `Desktop_IncenseBurner01` (155), mourning pose `NPCStanding_Mourn` (35) | |
| Wreckage and work | `OPMineCartRubble01` (343), collapsed catwalk `CatIndWalkSm1WayB01_Broken01_CollapseStatic` (60), `PI_Scaffolding*` (100), `PlasticTarps_Pile*` (394), `Welder01Static` (156), `FloodLamp_HandheldOn01` (1,297) | |
| Paper litter | `TrashPaperFlat_WithText_*` (1,971), children's drawings `TrashPaperFlat_WithKidsDrawingOnPaper_*` (67) | |
| Behaviour furniture for the living (4.10) | 1,036 furniture forms. Placed: inspect and clipboard 2,436; lean and guard 3,797; rummage and search 792; sweep 482; repair 389; weld 314; kneel and pray 394; captive markers 531; wounded markers 506; surrender 47; cower 39; mourn 39 | 53,643 |

Starfield has blood only as decals, no noose, few restraints (2% of tableaux), and no cobweb or dust layer besides the dusty corpse skin. Age has to be told by the corpse variant, dried blood, bones and what stands around.

**Wall writing.** The 2,870 placed letters form about 500 groups and 260 distinct words or phrases (reconstructed by position, `g_graffiti.py`): room labels (AMMO, BUNKS, MEDS, VAULT, CAPTAINS, FOOD, CLINIC, REPAIRS, CLOSED), claims (OURS, FLEET, JOIN US), warnings and notices (BEWARE, PRIVATE, PLEASE KNOCK), tallies made of the letter I (one runs past 100 strokes), a few names, jokes, and a handful of pleas of two to five words. Vanilla uses it at outlaw sites only. A generator that can write a name, a warning or a count on a wall has a story tool no vanilla procedural site has (needs probe P-S7).

### 2.8 Techniques and tones (CODED)

Share of stories using each technique, all games: the reader knows more than the writer 56%; a named object in the room 40%; a callback 39%; a named cast 36%; understatement 35%; a punchline 31%; dated entries 27%; a marked personal voice 26%; official against private version 20%; a list or inventory that tells 18%; two sides 17%; ordinary matters first 15%; an unreliable writer 14%; addressed to a loved one 10%; a system's voice 9%; misdirection 8%; addressed to the finder 6%; unfinished 5%; a code in the text 4%; voice decay 4%; redaction 4%; a countdown 2%; a child's voice 2%.

Tone, all games: dark comedy 29%, comedy 22%, tragic 21%, bitter 20%, menace 19%, dread 18%, mundane 18%, clinical 16%, warm 15%, wistful 14%. Starfield against the Fallouts: less dark comedy (20% against 33 to 35%), more plain comedy, bitterness, warmth and wistfulness. Starfield is earnest where Fallout is sardonic.

### 2.9 What the best have and the flat lack (CODED)

Difference in mean mark between stories with and without a feature (all 937; mean 3.56):

| Raises the mark | With / without | Lowers the mark | With / without |
|---|---|---|---|
| Voice decays | 4.47 / 3.53 | No reveal | 2.93 / 3.76 |
| Four or more beats | 4.11 / 3.18 | Mundane tone throughout | 2.98 / 3.69 |
| A child's voice | 4.38 / 3.55 | Weak tie to the room (0 or 1 of 3) | 3.15 / 3.74 |
| Room fully pays off the text (tie 3 of 3) | 4.13 / 3.38 | A single text | 3.21 / 3.70 |
| Callback | 4.02 / 3.27 | No payoff in the place | 3.33 / 3.79 |
| A twist | 4.10 / 3.39 | Under 120 words in all | 3.02 / 3.70 |
| A countdown | 4.24 / 3.55 | | |
| Reader knows more than the writer | 3.83 / 3.22 | | |
| A last entry | 4.04 / 3.43 | | |
| Ordinary matters first | 4.05 / 3.48 | | |
| Three or more texts | 3.79 / 3.24 | | |
| Misdirection | 4.08 / 3.52 | | |

Length helps up to a point: stories of 250 to 500 words average 3.68, of 500 to 1,000 words 3.96. Comedy alone does not (3.45 against 3.59); dark comedy does (3.86 against 3.44).

**The best, by game, and why (reader's reason in brief).**

| Game | Records | Why it works |
|---|---|---|
| Starfield | `RL003_DataSlate_ShortStraw01`, `02` | Two notes of a few lines: the one outside gives the trick away; the dead man inside still blames luck |
| Starfield | `SE_KT07_RobotFriendFoe_*` | Four crew read one fault four ways; a joke threat becomes the trigger |
| Starfield | `SE_KT10_TurretAttack_*` | The traitor's plan needed real names; a joker's nicknames broke it. No text says so: his body does |
| Starfield | `SE_JM01_Terminal_Genesis`, `SE_JM01_Note` | A report form that breaks down field by field |
| Starfield | `RL036_DataSlate_PvtLog`, `_PfcLog`, `_CaptLog`, `_RolfeReply` | The soldier called mad was right; the kind captain's party dooms them; nobody compared notes |
| Starfield | `LC107_CaptainsComputer_DesktopSubMenu_Evals`, `CF07_LegacyLog_Slate001` on | Staff evaluations plant each flaw; the logs pay them off one by one |
| Fallout 4 | `DN015_*` (Cambridge Polymer Labs) | One inbox per person, each half right; last messages never read |
| Fallout 4 | `DN020_StudentTerminalRustySub` | The writer's spelling improves with each dose: style is the plot |
| Fallout 4 | `DN076_GabrielTerminal` | Each dated entry is one reasonable step down; he sees it and stops writing |
| Fallout 4 | `TheaterPOI_SubTerminal` | A child reports round-ups without understanding them |
| Fallout 3 | `Vault106*` | Calming memos, then notes sharing one colour motif, then a terminal that turns on the reader |
| Fallout 3 | `LamplightHolo01` to `05` | The recorder passes from voice to voice; each new one silently reports the last one's loss |
| New Vegas | `VVault11*` | Candidates campaign to lose; the reason waits at the bottom |
| New Vegas | `NVDLC02EVSurvivalistTerminal` | Clipped soldier's facts crack into one repeated sentence |
| Skyrim | `dunFrostflowAbyssJournal02`, `03`, `dunFrostflowAbyssNote03`, `04` | A family blames each other for noises; the notes below correct them |
| Skyrim | `dunAlftandManifestJournal01` and the four journals | A crew list becomes a casualty list, each diary suspecting the wrong person |

**The flat, and why.**

| Game | Records | Why it fails |
|---|---|---|
| Starfield | `SFFLDR022_Terminal_Boss` | A delay notice and a parts list: no names, no reason, no consequence |
| Starfield | `RL029_LabExperimentsTerminal01_Genesis`, `02` | Long invented science with no person and no worry; only the bodies beside it make a point |
| Starfield | `RL040FreddyDataslate`, `RL040SashaDataslate` | Complaints about weather; no job, no goal, nothing that belongs to this place |
| Starfield | `DR011ClossonDataslate` | An escape note that never says from whom or why |
| Starfield | `DR021_DataSlate_FireExtinguisher` | Exists to excuse a key |
| Starfield | `EAW_Note_SuicideNote1_1` | States despair with no person, object or place behind it |
| Starfield | three `EAW_*ComputerMenu_01` terminal menus | The same journal copied onto three terminals |
| Fallout 4 | `BoS_AirportTerminal_LibertyPrimeWarehouseSub01` | Progress reports retelling the player's own errands |
| New Vegas | `VMS21MurderTapes` | A label that tells the player what they are supposed to hear |
| Skyrim | `dunHarmugstahlJournal01` | Two neutral paragraphs explain the creatures; no person, no cost, no turn |
| Fallout 3 | `DLC02HolotapeMountain3` | Shouted exposition with stock patriotism |

In one sentence each. **Good:** a particular person wants a particular thing, says so in an ordinary voice, is wrong about something the reader can see, and the room shows the end. **Flat:** information with nobody in it.

### 2.10 Targets: what "better than vanilla Starfield" means in numbers

| Measure | Vanilla Starfield | Best game | Target for generated sites |
|---|---|---|---|
| Text-bearing sites with no story | 22% | 0% (New Vegas) | 0%: a site either has a story or has only functional texts and traces |
| Texts that belong to no story | 51% | 9% (Skyrim) | at most 15% (signs, labels, manifests) |
| Stories with a reveal | 73% | 82% (Skyrim) | 100% of story sets (small anecdotes exempt) |
| Stories the room pays off (tie 2 or 3 of 3) | 68% | 81% (Fallout 3) | 100% by construction (4.7 rule R5) |
| Stories with four or more beats | 42% | 46% (Fallout 4) | at least 60% of story sets |
| Stories with a callback | 42% | 45% (Fallout 4) | at least 80% (a motif is part of every schema) |
| Body tableaux staged | 18% | 49% (Skyrim) | at least 60% of placed bodies |
| Mean mark by the same rubric, blind | 3.45 | 3.73 (Fallout 4) | at least 3.9, judged blind against vanilla sheets (7.1) |
| Same text on several terminals | happens | | never (use-once ledger, 4.12) |

---

## 3. Starfield voice and lore

Counts in this section are DATA from 2,713 unique Starfield documents (231,344 words) and 172,251 dialogue lines (1.93 million words), `v_stats.py` and `v_lex.py`. Faction labels come from the hand-coding and from editor-id prefixes. The reading behind the descriptions was done on private samples (`v_read.py`).

### 3.1 The house voice

- **Plain, present-day, casual American English.** First person in 66% of slates, notes and terminal entries. Contractions in 62%.
- **Short.** A slate or note has a median of 71 words (a tenth are under 26, a tenth over 160). A terminal entry 60 (a tenth over 137). An audio log 121 words in 7 spoken lines. (Unique texts of 8 words or more.)
- **Loosely formatted.** A "Label: value" line in 27% of documents; a word in capitals 20%; a question 17%; an exclamation mark 13%; an ellipsis 10%; a salutation line 10%; a sign-off with a dash 6%, with a bare name 6%; bullets 7%; a memo header (From, To, Subject) 5%.
- **Mostly undated.** 93% of documents carry no year. When a date appears it is month first: `MM/DD/YYYY`, `Month Dth, YYYY`, `MM.DD.YYYY` or `M-D-YYYY`, each in under 2% of documents. Never day first, never ISO, never a stardate. "Day 14", "Entry 3", "Log 7" in 3%; a clock time in 1.4%.
- **Mild oaths.** In 2.16 million words: "damn" 1,384, "hell" 1,115, "shit" 312, "ass" 265, "crap" 128; the strongest common English oath appears 16 times, 3 of them in documents. Generated text uses "damn" and "hell" freely, the next tier rarely and only for outlaws and soldiers, and nothing stronger.
- **Earnest, with workplace humour.** Food theft, bad coffee, shift swaps, a supervisor's pet rule. Starfield does not sneer at its people the way Fallout does (2.8).
- **Titles.** Of 774 slate and note titles, 29% are possessive ("<Name>'s Slate"). The nouns, in order: Slate (141), Note (38), Log (30), Report (22), Journal (16), Diary (16), Notes (15), Message (14), Letter (12).
- **Money and measures.** "Credits" in writing (37 per 100,000 words), "creds" in casual and outlaw use (21). Metric and US measures both occur (feet 33, miles 13, meters 9, kilometres 9 mentions). Time in hours, weeks, months; "cycles" and "shifts" aboard ships and stations (24 each).

### 3.2 Formats

| Format | Record | Shape in vanilla | Rules for generated text |
|---|---|---|---|
| Slate | `BOOK` with the data slate model (684 of 1,368 book records) | Title, then 20 to 160 words; sometimes two header lines (name and role, place); sometimes a sign-off | One thought per slate. A slate is personal: a note to someone, a list, a private log, a warning. 40 to 140 words. |
| Terminal | `TERM` pointing to a menu tree (`TMLM`); each entry a submenu with body text | A desktop with 2 to 6 entries; entry median 60 words; mail with From, Subject, Date; logs headed by name, role, facility; coded ids and status lines | A terminal is institutional: logs, mail, orders, records, machine status. Entries of 30 to 120 words. Newest entry may be listed first. |
| Audio log | `BOOK` type 3 that plays a scene; no page text | 7 lines, 121 words; one speaker as a rule, sometimes two; starts with who is speaking or in mid-thought; ends cut off or signed off | Needs voice (section 5.6). Until then the same content as a "transcript" on a slate or terminal, which is what sample 5 is. |
| Wall writing | letter decals | 1 to 3 words | Up to 12 letters a line, two lines (4.8). |
| Paper | `TrashPaperFlat_WithText_*` statics (not readable) | Set dressing | Dressing only. |

Headers seen often enough to imitate in form (not in wording): a name with a role and a facility over a personal log; From, Subject, Date over a mail; an id made of letters, digits and dashes over a work order; "Status:" with one word.

### 3.3 Style guide by faction

The measured columns are the share of that faction's documents with the feature. Norm for all Starfield documents: contractions 62%, an oath in 8%, median sentence 10 words.

| Faction (documents read) | Register, measured | What they write | Words and names | Never |
|---|---|---|---|---|
| **United Colonies**: military, SysDef, Vanguard, MAST (210) | Longest sentences (median 13). Field lines 30%, capitals 33%, dated 13%, memo headers 13%, dash sign-off 18%, oaths 10% | Duty logs, incident reports, rosters, orders, redacted files, admin notices; letters home | MAST, SysDef, Vanguard, UC Navy, Marines; Commander, Lieutenant, Ensign, Sergeant, Private; starstation, patrol, evacuation, "auth"; ships "UC <virtue>" | Dialect (2%); disrespect to the chain of command in an official text (the private text beside it may) |
| **Freestar Collective**: Rangers, militia, Akila and Neon civic life (60) | Folksy. Contractions 68%, dialect words 8% ("ain't"), memo headers 17%, dated 15% | Rangers' dated journals, council notices, wanted and bounty papers, farm and town notes | Rangers, Marshal, Deputy, the Collective, the council, freedom, town, farm; Akila, Neon | Corporate euphemism; UC ranks |
| **Corporate**: Ryujin, Neon firms, companies anywhere (176) | Field lines 38%, memo headers 11%, "our" everywhere, oaths 6% | HR memos, evaluations, budgets, marketing, issue tickets, recordings of meetings | Industries, director, executive, chief, marketing, budget, position, evaluation, "terminated"; soft words for hard acts | Dialect; plain statements of blame |
| **House Va'ruun**: Dazra, the embassy, pilgrims (347) | Formal. Contractions 32% (half the norm), oaths 2%, dialect 0%. "must", "will", "cannot", "perhaps" | Project updates, sentence records, sermons, house business, pilgrim notes | the Great Serpent, the House, serve, heretics; family names are house names with an apostrophe (four houses give most of them); dates as MM.DD.YYYY with dots; the three-word closing formula "All Must Serve" | Jokes about the Serpent; casual contractions in anything official; the UC's or Freestar's ranks |
| **Va'ruun zealots** (in the 347) | As above, harsher, shorter | Threats, vows, orders | the Serpent's Crusade, heretics, unbelievers | Doubt |
| **Crimson Fleet** (190) | Shortest sentences (median 9), median 59 words. Oaths 21% (highest), dated 2%, speaks to "you" | Captain's orders, threats, tallies, crew gripes, prisoner lists, loot splits | the Fleet, rook, captain, the Key, score, haul, cut, creds; SysDef as the enemy; ships "The <noun>" | Dates, forms, polite sign-offs. A pirate memo with a Subject line is a joke, and should be written as one |
| **Spacers** (41) | First person 90%, contractions 76%, dialect 17%, ellipses 20% | Scrawled notes, messages to "the boss", loot splits | boss, team, loot, the dig, stuff; "ain't" | Organisation, ranks beyond "boss", a cause |
| **Ecliptic** (14, thin) | Mercenary and corporate at once. Contractions 36% | Notices to all personnel, contract terms, handover notes, after-action summaries | personnel, equipment, the site, the client, the contract, automated | Sentiment in an official text; loyalty to anything but the contract |
| **The First** (11, thin) | Military, aggrieved | Orders, medical and security filings, talk of the war | "we", the Cavalry, mechs, the war | Loyalty to the UC or to Freestar's government |
| **Trackers Alliance** (3, thin) | Trade talk | Target sheets, contract paperwork, workshop logs | bounty, target, contract, tracker | |
| **Terran Armada** (7, thin) | Cold, triumphal | Status reports with open and closed states, ship orders | ships "TA <name>"; Terran | Warmth |
| **Science outposts** (200) | Field lines 40% (highest), contractions 45% | Experiment logs with subject, specimen, results; lockdown and warning notices; a researcher's dated private log | Dr., specimen, subject, results, species, biome, compound | Certainty that turns out right |
| **Miners and industry** (196) | Shortest documents (median 50 words), dated 15% | Shift notes, safety notices, claims, pay complaints, survey summaries | site, extraction, phase, contract, yield, bonus, tons, survey, the company, foreman | Long reflection |
| **Settlers and homesteads** (100) | Contractions 72%, first person 79% | Family notes, diaries, lists, a child's drawing | food, robots, mom, dad, cabin, homestead, community, a branded snack | Institutional voice |
| **Machines** | Status lines, error numbers, "Warning:" | System logs, automated notices | Model A, Model S, offline, error | "I", unless that is the story |

Thin rows (Ecliptic, the First, Trackers, Armada) rest on few vanilla documents plus dialogue. For them the style guide is a proposal for marth to confirm, not a measurement.

### 3.4 Names (DATA)

- **People.** 1,725 unique named characters; 61% are a given name and a family name. Every faction but one mixes names from many of Earth's languages; no faction is one culture. The exception is House Va'ruun: family names are house names with an apostrophe, given names have their own sound. Titles used before names, in order of frequency: Dr., Captain, Chief, Commander, Ensign, Lieutenant.
- **Ships.** "UC <name>" for the navy, "ECS <name>" for an old colony ship, "TA <name>" for the Armada, and "The <name>" or a bare name for everyone else.
- **Generated names.** Drawn from our own lists of given and family names. Checks: the full name matches none of the 1,725 vanilla names; a family name used by a vanilla lead is avoided; a site's cast has no two people with the same given name or the same initial pair. `k_names.py` does the first check today.
- **Setting names.** Factions, cities, planets, companies and products of the setting are the shared world of every Starfield mod, and a story cannot be "in the Starfield universe" without them. They come from a fixed whitelist. Canon characters are never used, not even by mention (decision S10).

### 3.5 Calendar and timeline (DATA: the game's own kiosks, museum texts and lines)

The present is 2330. A generated date must fall on the right side of these:

| Year | Event |
|---|---|
| 2140 | A slower-than-light colony ship leaves Earth |
| 2159 | United Colonies founded |
| 2160 | New Atlantis founded |
| 2167 | Cheyenne system claimed |
| 2188 | Freestar Collective founded |
| 2196 to 2216 | Narion War, ended by treaty |
| 2203 | Earth uninhabitable |
| 2217 | Trackers Alliance formed |
| 2230 | House Va'ruun makes contact |
| 2231 | Freestar Rangers founded |
| 2240 | Crimson Fleet formed |
| 2263 | The Va'ruun founder dies; his house sues for peace |
| 2307 | Ryujin Industries founded |
| to 2311 | Colony War, decided at Cheyenne. The Armistice outlaws mechs and xenoweapons and caps fleets. (Start year not found dated in the texts scanned; INFERRED 2308.) |
| 2315 | Neuroamps sold to the public |
| 2330 | Now |

In-world documents may be wrong on purpose: a child's homework gives a wrong war date (`SFFL_SE_EC01_GloriaHomework_HistoryUC`). The table above uses the official sources.

### 3.6 What Starfield never does (DATA, counts in 2.16 million words)

- No internet (0), phones (4), television (1), dollars (6), e-mail by that name (4).
- No hyperspace (0), almost no "warp" (8) or "FTL" (2). Travel is by grav drive and grav jump. Fuel is helium-3.
- No blasters (0), cyborgs (0), androids (3), nanites (0), psychics (2), zombies (1). Lasers, robots and turrets exist.
- "AI" as a word for a thinking machine: once. Robots are "Model A" and "Model S" and are not people.
- No thinking aliens. "Aliens" and "creatures" mean animals.
- "Starship" is spoken (119) but rarely written (11). People write "ship".
- No stardates, no invented month names, no invented units of time.

### 3.7 Lore rules as machine checks

| Id | Check | Data it needs |
|---|---|---|
| L1 | No date after the present; no date before the writer's faction existed (table 3.5); a writer is between 16 and 100 at the date | Chapter day, faction table |
| L2 | A date uses one of the four vanilla formats; Va'ruun texts use theirs; at most one text in four carries a full date | Format table per faction |
| L3 | Banned technology (3.6 list) never appears. Mechs and xenoweapons appear after 2311 only as wrecks, contraband or memory | Word lists |
| L4 | Ranks, titles and unit words belong to the writer's faction (3.3) | Rank table per faction |
| L5 | Authorities named in a text match the zone: SysDef and the Vanguard in UC space, Rangers in Freestar space, nobody in unclaimed space | The war layer's zone owner |
| L6 | A faction appears as holder or visitor only where the faction table allows it; a civilian founding only in a zone that was at peace (4.6, rule W1) | Faction table, zone history |
| L7 | Money is credits. Measures are the ones in 3.1 | Word lists |
| L8 | No vanilla character's full name; no vanilla location name for a generated site | Name lists from the plugins (not shipped: shipped as hashes) |
| L9 | Setting names come from the whitelist and are used with the right kind (a city is not a company) | Whitelist with kinds |
| L10 | Per-faction style in band: contraction rate, oath rate, median sentence length, dialect words within the measured range of 3.3 | Style table |
| L11 | Va'ruun: no jokes at the Serpent's cost, no contractions in official documents | Flags on texts |
| L12 | Tone limits set by marth (decision S11): the list of themes that are never generated | Theme tags on schemas |
| L13 | Biome truth: a text speaks of cold, heat, air, storms, animals only as the planet has them; nobody breathes where there is no air | Planet record |
| L14 | A text never states the player's name, level, past or choices | Token check |

---

## 4. The story algorithm

All of section 4 is design unless marked. Field names of the layout and of `SITS` are those of `PLAN-PROCGEN.md`.

### 4.1 Principles

1. **One model, three renderings.** Props, texts and the behaviour of the living are all derived from one model of what happened at the site and when. Nothing is placed that the model does not explain. This is what keeps a calm guard from standing beside a fresh body.
2. **Stories are written; staging is generated.** Plots and texts come from a library made offline (section 5). At run time the algorithm chooses a story, casts it, binds it to rooms, renders it for the site's state, and checks it. It never invents a plot or a sentence.
3. **Depth is order.** The hook is near the entrance, the reveal is deep, and the order of writing does not have to match the walk (2.5).
4. **The present outranks the past.** What the player sees first is who lives here now. Older events show only as what the present holder left, missed, sealed or kept.
5. **A site has a history.** Each change of holder or condition adds a chapter; older chapters fade (4.14).
6. **Fail small.** A story that cannot be bound or fails a check is dropped for a smaller one. The last step is a site with traces only. A broken story is never shown.
7. **Integers, fixed data, nothing stored as text** (4.13).

### 4.2 Inputs and outputs

| Input | From | Used for |
|---|---|---|
| Rooms with module id, content class and special kind; corridors | layout | Where beats can go; what a room is (quarters, mess, medbay, brig, power control) |
| Walk graph, critical path, discovery rank of each room, dominators | layout core (the walk graph of validation rule V3) | Order of hook, clues, reveal (4.7) |
| Gates, key rooms, colours | layout | Key hints (4.9) |
| Secrets and their hint slots; boss room and the quiet room before it; vault | layout | Payoffs, the boss's papers |
| Load edges and their reason (`PLAN-PROCGEN.md` 12.9) | layout | The reason is a story fact; the lower part can hold the oldest chapter |
| Slots by role in each module | module library | Binding (4.8) |
| Damageable sections | layout | Damage chapters; accidents that are part of the building |
| `builder`, `holder`, `prev_holder`, `holder_changes`, `holder_since` | `SITS` | Chapters, stances |
| `condition`, `damage_mask`, `repair_done`, `force`, `zone_state` | `SITS` | State rendering, live behaviour |
| The event behind each change: who attacked, with what outcome (forced out, evacuated, withdrew, abandoned, deal), game day | war layer | Chapter kind, fates of the cast (4.14) |
| Zone status now and at founding (at peace, contested, militant), the authority, its response time | war layer (`DESIGN.md` Phase 5a) | World rules (4.6) |
| Planet: air, temperature, hazard, life, biome; system | planet record | Corpse ageing, lore check L13, which stories fit |
| Site identity, campaign id | `PLAN-PROCGEN.md` 5.4 | Seeds |
| Story library and its revision | our data | Schemas, text sets, prop groups, name lists |
| Signatures of nearby and recent sites | our store | Story distance (4.12) |

| Output | Form |
|---|---|
| Chapter records | Stored (4.14) |
| Per bound slot: a prop group with its state, or a text id with its variation values, or a live binding | Stored with the chapter; applied to references by the dressing pass |
| Cast table: names, roles, fates, who knew whom | Stored |
| Fact table | Stored |
| Story sheet | Offline and debug only: the review format of 7.1 |

### 4.3 The story model

| Element | Holds |
|---|---|
| **Cast member** | Role in the story (foreman, newcomer, skimmer), faction, job or rank, name (from our lists, by seed), fate (alive here, left, evacuated, dead here, dead elsewhere, captive, missing), what they know, whom they knew |
| **Fact** | A typed statement that is true in the model: the cause of the collapse, where the stash is, who took the money. A cast member may hold a **belief** that differs; that is how a "wrong explanation" is represented |
| **Event** | Day, actors, kind, room, the earlier events that caused it; the facts and traces it produces |
| **Trace** | A physical result of an event at a place: body, blood, damage, barricade, wall word, stash, missing item, sealed door. It has an age, a chapter, a durability (structure, fixed, loose, organic) and a visibility (open, hidden, sealed) |
| **Text** | Carrier (slate, terminal entry, wall, audio), author, day written, addressee, the facts or beliefs it states, which fact it reveals, where such a text would lie, while which state it exists, what use it is to the player (key hint, stash, warning) |
| **Live binding** | Which of the living does what, where; which scene or event may fire, on what trigger |

A **schema** is this graph with open parameters: roles instead of people, room kinds instead of rooms, relative days. An **instance** is a schema with cast, rooms and days filled in.

A small **timeline step** runs the events in order and applies the rules of 4.4 and 4.14 (a takeover removes bodies in open rooms, a repair removes rubble). Its result is the state of every trace and text today. Props and texts are placed from that result, so they agree with each other by construction. The checks of 4.11 are the second line.

### 4.4 Time layers: what survives a change of holder

`PLAN-PROCGEN.md` 5.5 rules that a takeover clears bodies, blood, debris and loose items, and keeps the structure and secrets. The story layer refines that rule per kind of trace, and records what the new holder did, because that act is itself story.

| Element from an earlier chapter | In rooms the new holder uses | In a sealed, secret, collapsed or hazardous place |
|---|---|---|
| Bodies | Removed. What was done with them is stored as a fact (bagged and shipped, buried outside, dumped, burned, displayed) and may leave one trace: grave markers in the yard, body bags in a cold room, nothing | Stay, and age (4.8) |
| Blood, casings, debris | Removed. A holder with low upkeep leaves one or two dried stains | Stay, dried |
| Damage to the structure | Stays until repaired | Stays |
| Barricades | Removed or reused, by stance (4.5) | Stay |
| Terminal entries | Stay in the machine below the new holder's entries, unless the stance is "cleared": then a purge notice remains, and one entry the purge missed | Stay |
| Loose slates | Removed. Exceptions: slates in hidden places (under a bunk, in a vent, in a locked locker) stay; one or two may be kept in a "found papers" spot where the new holder would keep them | Stay |
| Key hints | Removed with the old keys | Hints to secrets stay |
| Wall writing | Painted over or defaced by holders whose `over_builder` says so; the old word may stay readable under the new one | Stays |
| A stash | Found and emptied (the open, empty container stays as a trace), or missed | Missed |
| Personal things | Binned, boxed, or kept as trophies | Stay |
| Graves and memorials | Respected or defaced, by stance | |

Three consequences:
- **The secret room and the sealed section are where old stories live.** A past chapter's bodies and its payoff are bound there first. This fits the layout rules: secrets are optional and survive takeovers (`secrets_open` is kept).
- **The terminal is the site's memory.** It is the one place where chapters stack in order, each holder's entry above the last. The "successor's entry" device of 2.6 comes free.
- **The player's own slates are safe.** A slate the player picked up stays readable after the site has moved on (engine note in 6.4).

### 4.5 Stances: how the living relate to what they found

Every element of an older chapter that the present holder could have met gets a stance. The stance decides props, texts and behaviour together.

| Stance | Props | Texts | Behaviour of the living |
|---|---|---|---|
| **Unaware** | The old element untouched, behind a secret or a seal | None by the holder | Nobody goes there |
| **Ignored** | Untouched in a room the holder does not use; dust, lights off | A passing remark at most | No patrol node in the room |
| **Looted** | Containers open and empty, bodies stripped where bodies may remain, the valuable part gone | A tally or a split list | Rummage and search poses on first days |
| **Cleared** | Element removed; clean patch, body bags or graves, stacked rubble | A report or an order to clean | Sweep and wipe poses; a work detail |
| **Sealed** | Door locked and barricaded, a warning word on the wall | An order: nobody goes in; a reason that may be wrong | A guard faces the door, or nobody comes near |
| **Repurposed** | The old room in a new use: a lab as a still, a vault as a brig, a shrine as a store | A remark about the old use | Normal use |
| **Honoured** | Candles, a covered body or a marker, a personal item set upright | A eulogy, a name list | Mourn and pray poses at set hours |
| **Feared** | Warning word, barricade, lights out, charms or offerings at the door | Rumours; conflicting accounts | No patrol; a nervous idle nearby |
| **Exploited** | The old danger put to use: an old hazard as a trap, an old secret as an escape route | An instruction | Combat slots face it as an ambush |
| **Cause** | Victims in a place chosen for them: brig, pit, cold store, airlock | Orders, boasts, a ledger | Guards, a captive pose |
| **Investigating** | Markers, crates of evidence, a terminal left on the old records | A dated incident log with open questions | Inspect and clipboard poses at the scene |

**Defaults by faction** (a weight column in `data/factions.toml`; the thin factions of 3.3 are proposals):

| Holder | Usual stances | Bodies it finds | Old texts | Its own dead |
|---|---|---|---|---|
| UC military, SysDef | Investigating, cleared, sealed with a sign | Bagged, logged, shipped out; the incident report counts them | Archived and cited in the report; slates taken as evidence | Shipped home |
| Freestar Rangers, militia | Cleared, honoured | Buried outside under markers | Kept in a box for next of kin | Buried on site |
| Corporate | Cleared without a record, sealed as a cover-up, exploited | Removed quietly; one private entry admits it | Purged; one entry missed | An "incident" memo |
| Va'ruun zealots | Honoured for their own, feared places, cause | Burned, or left as a warning in a set place | Ignored | Rites and candles |
| Crimson Fleet | Looted, repurposed, exploited, cause | Dumped outside; a trophy kept | Read for leads, mocked, written over | A tally on the wall, a locker left shut |
| Spacers | Looted, ignored, unaware | Stripped and left in rooms they do not use | Ignored | Ignored |
| Ecliptic | Cleared, sealed, exploited | Bagged and stacked for collection | Collected for the client | A contract clause |
| The First | Cleared, honoured for their own | Buried in rows | Filed | Military graves |
| Civilians (returning after an evacuation) | Honoured, cleared, feared | Buried; a memorial | Kept | A memorial |
| Robots with no owner | Ignored: they work around what lies there | Left | None | None |
| Creatures | None | Dragged to the nest | None | None |

**The corpse rule.** A human body may lie in a room the holder uses only if one of these holds:
1. Nobody holds the site.
2. The holder is the cause, and the body is in a place the holder chose for it (stance "cause"), within that faction's limit below.
3. The room is not in the holder's use: sealed, secret, collapsed, hazardous, or behind a gate the holder has no key for.
4. A live event is in progress or just over, and the site is in the matching state: alarm lights, wounded, people at the bodies (4.10).
5. The player made it.

Otherwise the body is bagged, buried or gone, and the stance says which. Limits for case 2: UC, Freestar and corporate holders never; Ecliptic bagged only; Crimson Fleet one display or a brig; zealots one display; Spacers in unused rooms only.

There is also an engine reason for the rule: vanilla actors have "notice corpse" lines (9 topics, 101 lines) and react to bodies they detect (DATA). Whether a set-dressing corpse triggers that reaction is probe P-S13.

### 4.6 Story kinds, and the world rules that limit them

**World rules.** They come from marth's rulings and from `DESIGN.md` Phase 5a, and they are checked (4.11).

| Id | Rule |
|---|---|
| W1 | **Civilian settlement follows peace.** Civilian, settler and corporate holders found sites only in zones at peace. When the zone turns contested or militant, the site is either **protected** (an authority garrison shares it) or **evacuated** (its people leave alive). It is not slaughtered. |
| W2 | **Raids on civilians are rare and answered.** A Spacer or pirate raid on a civilian site in a peaceful zone is rare, and the authority arrives in time. Its stories are: a raid repelled, a responder's report, a close call, a theft, a kidnap that fails or is in progress. Deaths are few and named. |
| W3 | **A massacre of civilians needs a cause from this list:** (a) the site was founded outside every authority's zone, and its record says so from the start; (b) the cause was not an armed faction: accident, creature, sickness, environment, machine; (c) the response failed for a stated reason that the story shows (the call was never sent, a storm, the distance); (d) one to three people refused to leave at an evacuation; (e) the cause was inside: betrayal, a cult, a person going under. At most 5% of civilian sites carry such a story (first value, decision S19). |
| W4 | **Militant sites are held by comrades.** Their people are tied by service and command; family ties are rare there (4.14). Civilian sites carry family ties. |
| W5 | **Who can be where** follows the faction table and the capture matrix of `DESIGN.md` Phase 1b (lore check L6). |

**The kinds.** Each kind has two to six authored story sets in the library (section 5). "Mark" is the mean reader mark for that kind in the corpus (2.3). Weights: 0 never, 1 rare, 2 normal, 3 favoured, for militant authority (MA), militant outlaw (MO), corporate (CO), civilian (CI), and for a site nobody holds (EM, past chapters only).

| Kind | What it is | Told as | Bodies | MA | MO | CO | CI | EM | Mark |
|---|---|---|---|---|---|---|---|---|---|
| Failed venture | An enterprise folds without violence; people vote, sell, leave | Past, or present ("the money is gone") | None | 0 | 1 | 3 | 3 | 3 | new |
| Ignored warning | Someone saw the danger and work went on | Past; damage is part of the building | Few, sealed | 1 | 1 | 3 | 2 | 3 | new |
| Skim | Someone steals from the operation; the ledger and the stash disagree | Present or past | None or one | 1 | 3 | 3 | 1 | 2 | 3.5 |
| Slow doom | Cut off; air, food, power or parts run out | Past | Deep or sealed | 1 | 2 | 1 | W3 only | 3 | 3.9 |
| The writer goes under | One voice changes entry by entry | Past | One, sealed | 1 | 2 | 2 | W3 only | 3 | 4.3 |
| Outbreak or incursion | Sickness or creatures inside | Past; present when the site is damaged | Yes; creature payoff | 1 | 2 | 2 | W3 only | 3 | 4.3 |
| Experiment | A test goes where it should not | Past or present | Subject or creature | 1 | 1 | 3 | 1 | 3 | 3.9 |
| Cover-up | Official and private versions differ | Past | Sealed room | 2 | 0 | 3 | 0 | 2 | 3.5 |
| Betrayal | One of them sold or killed the others | Past or present | Hidden | 1 | 3 | 2 | W3 only | 2 | 4.1 |
| Machine | A robot, turret or system does harm while reporting normally | Past or present | Few; live machines | 1 | 1 | 3 | 1 | 3 | 3.7 |
| Stash | Somebody hid something and left word, or meant to | Present or past | None | 0 | 3 | 1 | 2 | 2 | 3.6 |
| Prisoner | Someone is held here | Present | Live captive | 2 | 3 | 0 | 0 | 0 | 3.7 |
| Aftermath | Several voices on the takeover that just happened | Present | Per corpse rule | 3 | 3 | 0 | 0 | 0 | 3.4 |
| Last stand | They held a room to the end | Past | Sealed or ruined part | 2 | 2 | 0 | W3 only | 3 | 3.8 |
| Letters home | Family, a couple, a parent and child | Present or past | None | 2 | 1 | 2 | 3 | 2 | 3.6 |
| Belief | A rite, a fringe creed, a vow | Present or past | By faction | 0 | 2 | 0 | 1 | 2 | 3.7 |
| Expedition | A team went further down and did not report | Past; fits a load edge | Below | 2 | 1 | 2 | 1 | 3 | 3.5 |
| Con | Someone is being fooled and the reader sees it | Present | None | 0 | 3 | 2 | 1 | 0 | 3.8 |
| Slide | The boss's papers: reasonable steps downward | Present | None | 1 | 3 | 3 | 0 | 0 | new |
| The vote | A group decides its fate by vote, lot or rule | Past or present | None or one | 0 | 2 | 1 | 3 | 2 | new |
| Evacuation | Told to go: lists of what to leave, the last night | Past | None | 0 | 0 | 2 | 3 | 3 | new |
| Raid repelled | Damage, a responder's report, thanks, one wounded | Present | None or named few | 2 | 0 | 2 | 3 | 0 | new |
| Quiet post | Garrison life made human: boredom, a letter, a discipline matter | Present | None | 3 | 0 | 1 | 0 | 0 | 3.3 |
| Crew life | Outlaw life with a spine: a feud, a split, a bet | Present | None | 0 | 3 | 0 | 0 | 0 | 3.2 |
| Return | People come back to a place their side lost | Present | Graves, bags | 2 | 2 | 1 | 3 | 0 | new |
| Repair crew | "What we found": the crew logs what the damage uncovered | Present, while being repaired | Per corpse rule | 3 | 2 | 3 | 2 | 0 | new |
| Squatters | New people misread what the old ones left | Present | None | 0 | 3 | 0 | 1 | 0 | new |
| Survivor | One of the losers is still here: hiding, held, or turned | Present | None | 1 | 2 | 0 | 1 | 2 | 3.9 |

- "new" in the last column: not a kind of its own in the corpus coding. Failed venture, ignored warning, slide and the vote were added by the readers (2.3). Evacuation and raid repelled come from rules W1 and W2. Return, repair crew and squatters belong to the evolving story (4.14).
- The corpus's commonest kinds (plain workplace notes, gang business) are kept as **background** texts, not as a site's story. Each must still have a person and a want in it (2.9).
- The strongest kinds are weighted up overall, most of all "the writer goes under", which vanilla Starfield lacks.
- The weights are data in the faction table. The matrix above is my first proposal; marth confirms it (decision S17).


### 4.7 From beats to rooms

**Discovery order.** The layout core already walks the site for validation. It gives every room a rank: the order in which a player who follows the critical path first reaches it, with each side room placed at its branch. Depth is rank divided by the number of rooms. Room A **comes before** room B if every way from the entrance to B passes A (A dominates B in the walk graph, gates included). The rules use only these two notions, so they hold for every route the layout allows.

| Rule | Statement | Why |
|---|---|---|
| R1 Hook early | The first sign of a story (a prop group, a wall word, a short text) is in the first quarter of the order, on the critical path, in view from the route. The yard counts: graves, a flag, a word by the door | Vanilla's entrance quarter is its thinnest (2.1); a story the player does not notice by the second room is lost |
| R2 Reveal deep | The reveal is the deepest text of its story, in the last 40% of the order, never before the middle | 71% in the corpus (2.5) |
| R3 No spoiler | Each text has a level: how much of the truth it gives. If A comes before B, level(A) is at most level(B). Texts on parallel branches differ by at most one level. Only the reveal spot holds the top level | The reader may meet effect before cause, but never the answer before the question |
| R4 Texts lie where they would lie | A log at its author's desk or bunk. A letter at its reader's place, or at its writer's if never sent. Orders on a board in a common room. A last entry where the writer died or fled. Found papers where the finder keeps them | Split mailboxes (2.6); the placement itself tells who knew what |
| R5 The room pays off | A story set ends in something the place shows: a staged body, a stash, a locked thing and its key, a damaged section, a creature, a living person. The payoff is in the reveal room or the next room, within 12 m or in view | Stories with no payoff are marked 3.33 against 3.79 (2.5); this rule makes the tie to the room 3 of 3 by construction |
| R6 Key hints | A text that hints at a key lies on the near side of that key's gate and names a prop that really stands in the key room. At most one hint a key. The key can always be found without reading | `PLAN-PROCGEN.md` validation rules V3, V4, V8: a hint helps, it never gates |
| R7 Secrets | A text may hint at a secret. A secret room never holds a text or prop the main story needs. It is the first choice for the payoff of the oldest chapter | Secrets are optional and outlive takeovers |
| R8 The boss's papers | Private texts by the boss lie in the quiet room before the boss room, or on a desk behind the fight. The boss actor carries the name the papers use | "Papers before the boss" (2.6); the layout's pacing rule already puts a quiet room there |
| R9 Budget | One story text a room, two in the reveal room. No single slate over 160 words, no terminal entry over 140. Words a site: outpost up to 600, facility 1,200, complex 2,000, ultra 3,000 | Vanilla Starfield: median 689, top tenth 2,700 (2.1). Ours carries less text and more story |
| R10 One chapter a spot | A slot holds elements of one chapter. Exceptions: a terminal (entries stack) and a wall (new paint over old) | Keeps layers readable |
| R11 Not under fire | A text in a combat room sits off the fight line and is never the hook. Nothing the story needs lies inside a trap's trigger zone | The player must be able to read |
| R12 No dead rooms | Every empty-class room has at least one trace or prop group. The "ordinary life" beat lives in empty rooms: quarters, mess, storage | The layout plan's concept rule C9; empty rooms are the pacing |
| R13 Spread | Texts of one story are not in adjacent rooms unless one is the payoff. A story of four texts spans at least a third of the site's depth | Starfield's stories are scattered (2.6), and walking between clues is the pacing |

Binding is a small search: for each role of the schema, the candidate slots are those whose room kind and slot role fit; the rules prune; a fixed-order backtracking search with a step limit finds the first assignment, scored by how well depth targets are met. Sites are small (10 to 90 rooms, 4 to 12 roles), so this is microseconds. If no assignment exists the set is not used, as the layout plan already rules.

### 4.8 The prop grammar

A **vignette** is a prop group with a meaning: a family, a state, the props, an age, and the slot role it needs. Vignettes are authored as small pack-ins or reference lists per module slot role, from vanilla base forms only (2.7). The generator picks and places them; it does not scatter single props.

| Family | Says | Built from (vanilla forms, 2.7) | Slot role |
|---|---|---|---|
| Body at rest | Died where they lived: at a desk, in a bunk, on the floor by a door | Corpse form by role and age; chair or bed; a cup, a meal, a slate, a personal item | `desk`, `bunk`, `floor_vignette` |
| Body in flight | Died trying to get out or in | Corpse near a door or hatch; dropped tool or key; smear decals behind | `trail`, `door_seal` |
| Last stand | Held this room | Barricade statics facing the door; scorch and impact decals; bodies behind cover; emptied crates | `floor_vignette` in a room with one entrance |
| Sealed room | Someone shut this on purpose | A locked door behind `BarricadeGen_*` pieces, a welder left beside it, caution decals, a wall word, a lamp left outside | `door_seal`, `wall_text` |
| Stash | Somebody hid something | A container out of place, behind a panel or under a floor plate; scuff decals | `hidden`, the secret's own slots |
| Trail | Something was dragged, or someone bled, from here to there | Smear and splatter decals at three or more spots along a link | `trail` |
| Interrupted | Life stopped in the middle | A meal for several, cards, tools on an open panel, a half-packed bag | `desk`, `floor_vignette` |
| Packed up | They left in order | Stacked crates, bare bunks, labels, a list on the wall | `bunk`, `board` |
| Memorial | Somebody is mourned here | Candle set, a helmet or tool set upright, memorial bricks, a name on the wall | `shrine`, `grave` |
| Wall word | Somebody had one thing to say | Letter decals: a name, a warning, a count, a claim; at most 12 letters a line, two lines | `wall_text` |
| Tally | Somebody counted days, kills or debts | The letter I in rows, a crossed fifth | `wall_text` |
| Cage | Someone or something was kept | Cage statics, a bowl, a bedroll; a captive marker if someone is in it | `captive` |
| Work in progress | The site is being mended | Scaffolding pack-ins, tarps, welder, flood lamps, parts crates | `work` |
| Creature sign | Something lives here now | Nest and cocoon forms (`HiveNest*`, `HiveCocoon*`), dragged remains, scratch decals | `floor_vignette` |
| Contamination | The air or the floor is wrong | Hazard devices already in the trap list, used as nature; tarps, `BioHazard*` props, caution decals | `door_seal`, `floor_vignette` |
| Sleeping rough | Somebody lives here who should not | A sleeping bag in a store room, food tins, a lamp | `hidden`, `floor_vignette` |
| Celebration | They won, lately | Bottles, a flag over the old sign, loot stacked in the hall | `board`, `floor_vignette` |

**Tableau rule.** Every placed human body gets at least two telling props besides blood, and a pose that fits its room. Target: 60% of bodies staged (vanilla Starfield 18%, Skyrim 49%; 2.7).

**Age.** One table, checked against the chapter's day and the planet:

| Age of the event | Body | Blood | Around it |
|---|---|---|---|
| Under 3 days | `_Fresh` forms | Fresh decals | Lights still on, food out |
| 3 to 90 days | `_Dusty` forms | Dried decals | Dust, dead lamps |
| Over 90 days | Bones: `Skeleton_Human_*`, `MS_Skeleton_Human_FullBody` | None, or one dried stain | Bare; small things gone |
| Any age, no air or deep cold | `_Frozen` forms | Fresh-looking | As left |

The day limits are first values. Vanilla has no finer steps (2.7).

**Stance changes a vignette, it does not replace it.** A body at rest that was *looted* has its container open and its valuable prop gone. *Cleared*: the body is gone and a clean patch, a bag or a grave stands for it. *Sealed*: it is untouched behind a barred door with a word on it. *Honoured*: covered, with candles. *Feared*: untouched, lights out, a barricade and a warning. *Exploited*: the old hazard has a new trip wire. Each family is authored once with these states, the same way modules carry condition states.

**New slot roles asked of the module library.** `PLAN-PROCGEN.md` 3.2 gives `story` slots four roles: body, terminal, barricade, note. The grammar needs these in addition: `wall_text` (a flat wall strip at eye height, 2.4 m by 0.6 m or more), `floor_vignette` (2 m by 2 m of floor off the walk line), `desk`, `bunk`, `board`, `hidden`, `door_seal`, `captive`, `work`, `shrine`, `trail`, and for yard modules `grave`. Every room module should offer at least two of them. This is a request to the module spec, to be agreed before modules are authored in number (decision S16).

### 4.9 Texts in place

- **Carriers by holder.** Vanilla Starfield puts 20% of its texts on terminals and 77% on loose slates (2.1). By holder: UC, corporate and science sites lean to terminals (logs, mail, records); outlaws and settlers to slates and walls; Va'ruun to slates. The mix is a column of the faction table.
- **The terminal.** One generic terminal tree with entry slots. Entries are listed newest first. Entries of older chapters sit below, or under an "archive" heading. A private version of an official entry may sit behind a lock: reading it is optional, and it is where "official against private" stories keep the private half.
- **Slates.** Placed by rule R4. A slate on a body is that person's last word or a thing they carried. Vanilla puts under 3% of texts on bodies (2.1); we use it only for last entries and for "one note per body" sets.
- **Names.** The cast's names are inserted into texts at marked points, and the same name goes on that person's bunk label, locker and remains where the engine allows (probes P-S10, P-S8). Naming the living boss is part of tier T1 (4.10).
- **Keys.** A key hint is a normal story text with one extra duty (R6). Example of the craft: the hiding place follows from the character, so the hint reads as story (2.5). The layout plan lets a named guard carry a key card; the story supplies that guard's name and a line about them.
- **Starfield has no door codes typed by the player.** Corpus stories that end in a code become stories that end in a key place, a terminal unlock, or a stash.
- **Functional texts** (signs, labels, manifests, shift lists) are allowed up to 15% of a site's texts (2.10). They come from a run-time grammar (section 5, option A), because they need no voice.
- **Counts.** Outpost: 3 to 6 story texts. Facility: 6 to 12. Complex: 10 to 18. Ultra: 14 to 24. Vanilla's median site has 7 texts, half of them belonging to no story.


### 4.10 Live storytelling: what the living do

marth's point: a story told with bodies cannot share a room with people who behave as if nothing happened, and some stories need events. This section lists what vanilla gives, what we can drive, and the tiers to choose from.

**What vanilla provides (DATA).** Starfield has 2,594 quests, 9,673 scenes and 162,028 voiced lines. The parts a generated site can use without new voice work:

| Asset | What it is | Count |
|---|---|---|
| Behaviour furniture | Poses and loops an actor takes at a marker: inspect, clipboard, rummage, search the floor, sweep, wipe, repair with tools, weld, lean, guard, kneel, pray, mourn, cower, surrender, sit as a captive, lie wounded | 1,036 forms, 53,643 placed (2.7) |
| Generic lines by voice group | Greetings, idle remarks, alert and combat lines that any actor of the group says unprompted: `DialogueGenericGuards` (755 lines), `DialogueGenericEclipticANDSoldiers` (531), `DialogueGenericScum` (371), `DialogueGenericSpacers` (360), `DialogueGenericCitizens` (351), `DialogueGenericHouseVaruun` (350), `DialogueGenericRobotModelA` (155) | 18,384 greeting lines and 649 idle lines in all |
| Generic two-person talks | Short scenes two actors of a group play to each other: `DialogueGenericSoldierConvo01` to `05`, `DialogueGenericEclipticConvo01` to `05`; crowd talks `DialogueCrowdConvo001` to `006` | 10 scenes for soldiers and Ecliptic, 5 for Starborn; none for pirates, Spacers or Va'ruun |
| Overheard scenes | A template quest that plays a two-person scene when the player comes within earshot unseen: `EavesdroppingSceneTemplate` and 16 uses of it | 18 quests |
| Captives and wounded | `SQ_Captive` with rescue lines; scripts `DefaultCaptiveAlias`, `DefaultCaptiveWoundedAlias`; markers `LocStoryMysteryCaptiveMarker`, `LocStoryMysteryWoundedMarker` | 531 captive and 506 wounded markers placed |
| Ambush | Scripts `DefaultRefAmbushTrigger2`, `DelayedAmbushScript`; creature ambushers `SQ_CCT_Enviro_Ambusher*` | 27 quests |
| Alarm | `DNLocalAlarmScript`, `DNLocalAlarmTerminalScript`, `SQ_AlarmScript` | |
| Scene start on a trigger | `DefaultStartSceneOnEnterTrigger`, `DefaultStartSceneOnActivate` | |
| Planet encounters | `OE_*` quests that stage small situations at a site: a homestead under attack, a family in need, a dying wish, hostile humans arriving by dropship (`OE_KMK_HostileHumans_Dropship`) | 84 quests |
| Reaction to bodies | "Notice corpse" lines | 9 topics, 101 lines |

Vanilla's own limits matter here: voiced scenes are tied to their quests, and the only general-purpose talk is the generic lines and the ten soldier and Ecliptic scenes. Any new spoken sentence needs a voice (tier T4).

**What we can drive, by tier.** Each tier includes the ones before it. Effort is for the first working version after the probes pass; it does not include module authoring.

| Tier | What the player gets | How | Probes | Effort | Quality gain | Risk |
|---|---|---|---|---|---|---|
| **T0 Still life** | Props and texts agree with who holds the site and what state it is in. The living are placed by the normal population pass and behave generically | Sections 4.3 to 4.9 | Text delivery (6.6) | Part of the base generator | The floor: already above vanilla's procedural sites | Low |
| **T1 The living fit the story** | Occupants are placed in story-fitting poses and places: a guard at a sealed door, crews at work spots during repair, mourners at a shrine, a captive in the brig, wounded in the medbay after a fight, nobody in the feared room. The boss has the name the papers use. Generic lines play as vanilla plays them | Bind furniture markers and patrol nodes from the story model; exclude rooms from patrols; set the boss's display name; captive and wounded markers with vanilla scripts | P-S10 to P-S13 | 2 to 3 weeks | Large: this is what makes a site feel inhabited by these people and not by spawns | Low to medium: all by vanilla means |
| **T2 Events** | Things happen as the player advances. Each event is a small state machine with a trigger, a precondition from the story model, actions by vanilla means, and an end state stored in two bits | See the event list below | One probe an event | 1 to 2 weeks an event, after a shared base of about 2 weeks | Large for the events chosen; each is a set piece players remember | Medium: scripted actors meet the player's freedom |
| **T3 Overheard talk, vanilla lines** | Two occupants talk when the player comes near unseen | The eavesdrop template with the generic scenes | P-S12 | 1 to 2 weeks | Small: only soldiers and Ecliptic have scenes, and the lines know nothing of our story | Low |
| **T4 New spoken lines** | Occupants and audio logs speak our story | (a) subtitles only, no audio; (b) synthetic voices made from scratch, never cloned from any actor; (c) human voice actors | P-S9 for (a) | (a) days; (b) weeks plus review of every line; (c) open | (a) poor: silent mouths read as a bug; (b) uncertain, and a public mod with synthetic voices invites dispute; (c) best | High for (b) and (c): cost, consent, file size (about 1 MB a minute a language) |

**Events of tier T2** (each optional; marth picks, decision S1):

| Event | Precondition in the story model | What happens | End state |
|---|---|---|---|
| Ambush | Stance "exploited", or a crew-life set with a planned trap | Hidden occupants rise when the player crosses a line; the text that planned it lies beyond | Fired |
| Alarm and lockdown | Any organised holder | An occupant reaches a panel; lights go to alarm, propped gates close, the garrison converges. A text names the panel, so cutting it first is a real choice | Raised or cut |
| The captive | Kind "prisoner" or "survivor" | A live captive in the brig. Freed, the captive leaves, fights, or gives a hint (a key place, a secret). Vanilla rescue lines apply | Held, freed, dead |
| Raid in progress | The war layer reports an attack on this site now | Two factions fight as the player arrives; the site is in the "event" case of the corpse rule | Outcome to the war layer |
| Responders arrive | Rule W2: pirates at a civilian site in a peaceful zone | The authority lands some minutes after the player or the raid begins (`DESIGN.md` Phase 4 dropships) | Repelled or not |
| Evacuation in progress | Rule W1: the zone has just turned | Civilians carry and load; an authority detail covers them; a countdown text on the board | Gone at the next visit |
| Repair under way | Condition "being repaired" | Crews work; when shooting starts they flee or cower, and the repair stalls as the layout plan rules | Stalled |
| Standoff | Kind "betrayal" or a feud in a crew-life set | Two groups of the same holder face each other in the hall; the alarm, or the player's first shot, sets them on each other | Resolved |
| Surrender | `force` low and the boss dead | The last occupants surrender with the vanilla pose instead of fighting to the last | Surrendered |
| The hazard gets worse | A damaged section with a contamination or pressure story | The damaged section fails further on a timer once the player is inside, with the same tells as a trap | Failed |

**Rules for the living** (checked, 4.11):
- An occupant's place and pose come from the story model when the model has one for that slot, and from the normal population pass otherwise.
- Occupants never stand calmly in sight of a body that the corpse rule does not allow. That case cannot be generated; the check exists for the player-made case and for bugs.
- A room under the stance "feared", "sealed" or "ignored" has no patrol node and no sleeper.
- A text that says someone is alive and here means that person is placed, named, and stays in the story sheet until the player or the war layer changes it. A text that says someone is dead means no living actor carries that name.
- Events end in a stored state and never repeat after a load.

**Recommendation.** T0 and T1 for the first release with generated stories; T2 for three events at first (the captive, alarm and lockdown, repair under way), then one at a time; T3 only where it costs nothing; T4(c) later and optional; T4(a) and (b) not at all. Reason: T1 closes the gap marth named with vanilla means only, and it is cheap. T2 is where "ideally better than vanilla" is won, but each event must be probed in the game, which this project does late.

### 4.11 Checks

Every generated story passes all of these in the core, at run time and in the tools. A failure drops the story set and tries the next (4.13). "Must" checks have no tolerance.

| Id | Check | Kind |
|---|---|---|
| **Reach and order** | | |
| SV1 | Every text and vignette of a required role is reachable on foot under every allowed subset of damaged sections; optional ones are reachable or behind their own secret | must |
| SV2 | Rules R1, R2, R3 hold on the dominator order: hook early, reveal deepest, levels never fall | must |
| SV3 | Rule R5: the payoff exists, is in the reveal room or the next, and is in view or within 12 m | must |
| SV4 | Rule R6: each key hint is on the near side of its gate and names a prop that is placed; no hint points to a key that the present holder's roll has moved | must |
| SV5 | No required element is in a secret, a trap trigger zone or a combat fight line (R7, R11) | must |
| **Living state** | | |
| LV1 | The corpse rule (4.5) holds for every body placed, for the present holder, condition and zone states | must |
| LV2 | Every element of an older chapter that lies in a room the holder uses has a stance, and its vignette is in that stance's state | must |
| LV3 | Every text exists in the present state: its "while" condition is true. No order to guard a door that is gone; no repair log at a site not being repaired | must |
| LV4 | No text states as present a fact that the state contradicts: a person named as alive is placed and alive; a room called sealed is sealed; a count of crew is within the garrison the site will spawn, give or take a stated tolerance | must |
| LV5 | Ages agree: body form, blood state and dust match the day of the event and the planet (4.8 table) | must |
| LV6 | Behaviour agrees: rooms under "feared", "sealed", "ignored" carry no patrol node or sleeper; a "cause" stance has a guard or a lock; a site being repaired has crews and no traps | must |
| LV7 | Light agrees: a room the story calls dark, powered down or avoided has the zone state to match, or the text is not used | must |
| **Model** | | |
| MV1 | The fact table has no two facts of the same type and subject with different values. Beliefs may differ from facts only where the schema marks a wrong explanation | must |
| MV2 | Time order: every text is written after the events it reports and before its author's death or departure; every cause precedes its effect | must |
| MV3 | Knowledge: a text states only what its author could know at that day | must |
| MV4 | Cast: no two people of one site share a given name or initials; no name collides with vanilla (3.4) | must |
| **World and lore** | | |
| WV1 | Rules W1 to W5 (4.6): a civilian founding only in a zone at peace; a massacre of civilians only with a W3 cause, within the quota; a raid on civilians comes with responders or a W3(c) reason | must |
| WV2 | Lore checks L1 to L14 (3.7) on every rendered text | must |
| **Text** | | |
| TX1 | Every variation point is filled; no tag is left in the output; lengths within R9 | must |
| TX2 | Style of each text within its faction's band (L10) | offline gate |
| TX3 | Originality gate (5.4) | offline gate |
| **Variety** | | |
| DV1 | Story distance and use-once rules (4.12) | must |
| DV2 | Density: R9 budgets, R12, R13; story sets per room count as the layout plan's C9 | must |
| DV3 | Tone limits set by marth (L12) | must |
| **Chapters** | Section 4.14: CV1 to CV8, CC1 to CC7 | must |

Twenty-four checks here, fifteen more in 4.14, and the fourteen lore checks. "Offline gate" means the check runs when the library is built, on every text with every legal value of its variation points, so it cannot fail in the game.

### 4.12 Story distance: no site retells another

The layout plan's rule V9 keeps layouts at least 50% different within a scope: the same planet and the 200 most recent sites. Stories get the same scope and a measure of their own.

**Signature of a chapter:** the schema id and its variant (the twist); the cast shape (how many voices, which roles); the staging, as a multiset of (vignette family, third of depth, room class); the ids of its text units.

**Distance between two chapters,** 0 to 1,000:

| Part | Range | How |
|---|---|---|
| Plot | 0 to 400 | Different kind 400; same kind, different schema 250; same schema, different variant 120; same schema and variant 0 |
| Staging | 0 to 300 | 300 times (1 minus the weighted overlap of the staging multisets) |
| Text | 0 to 300 | 300 times the share of text units not shared. The same unit with other names counts as shared |

**Rules** (DV1):
- No text unit is used twice in scope. A ledger of used unit ids per planet and for the 200 most recent sites enforces it.
- The same schema and variant at most once a planet, and at most once in the 40 most recent sites.
- Distance at least 500 to every chapter in scope.
- A **site's** signature is the union of its chapters' signatures, weighted 1, 1/2, 1/4, 1/8 from newest to oldest. Inside one site, no schema, variant or text unit ever repeats, across all its chapters, for the whole campaign.
- If no story set passes, the depth is lowered (4.15) instead of repeating: an anecdote, then traces. The fallback is logged: `story.fallback site=<id> chapter=<n> reason=<distance|bind|check> depth=<D>`.

With a library of 300 sets and the scope above, the "once a planet" rule binds first on planets with more than about 100 generated sites of one holder kind. Section 5.5 sizes the library against that.

### 4.13 Determinism and save-safety

- **Integers only,** like the layout core: fixed-point weights, a counter-based hash for every choice (`pick = H(chapter seed, stage, index)`), fixed iteration order, a step limit on the binding search. The story core is part of the same library as the layout core and is built for the game, the tools and the viewer from one source.
- **The library is frozen data.** Schemas, text units, vignettes and name lists have ids that are never reused. A released item is never edited: a fix is a new id, and the old one is retired but stays in the plugin, exactly as the layout plan rules for modules.
- **What is stored is the binding, not the recipe.** For each chapter: the schema and variant, and which slot holds which element with which text id and variation values (4.14). After a library or rules update, a site the player knows renders the same story. This is the layout plan's option V-b applied to stories.
- **No text is stored.** Text is looked up by id in the installed language at the moment it is shown.
- **Our ids, not form ids,** in everything stored, so load order and plugin changes cannot break a save.
- **The fallback ladder:** full story set, a smaller set of the same kind, an anecdote, traces only. The last step always succeeds, because traces need only R12's one prop group a room.
- **Uninstall:** story references are deleted with the site's other references by the layout plan's deletion rules; a slate in the player's inventory needs the engine route's answer (6.4).


### 4.14 The evolving story: chapters

marth: when a site changes hands, and when its condition cycles, the story should update or evolve too. A site's story is therefore not one story but a **history**: a list of chapters, each told by its own layer of props, texts and live behaviour, the older ones fading into traces.

#### Chapters

| Kind | Opened when | Typical story kinds (4.6) |
|---|---|---|
| Founding | The site is created. The builder's time: why the place exists and who worked here | Any "past" kind; for a site still held by its builder, also a "present" kind |
| Takeover by force | The war layer changes `holder` after a fight | Aftermath, return, crew life, quiet post, prisoner, survivor |
| Moving in | A holder takes a site nobody held | Squatters, stash, crew life |
| Evacuation | Rule W1: the zone turned and the civilians were taken out | Evacuation |
| Homecoming | The same civilians, or their faction, come back after an evacuation | Return |
| Damage | `condition` becomes damaged, or `damage_mask` gains a section | The event's own chapter: who hit what; raid repelled for civilians |
| Repair begins | `condition` becomes being repaired | Repair crew |
| Repair ends | `condition` returns to in use | A closing entry; no new story set |
| Abandonment | The holder goes and nobody follows | Failed venture, evacuation, the vote; a "last day" layer |
| Ruin | Long neglect | No new texts; ageing, creatures, weather |
| The player's assault | The player kills the boss or most of the garrison, and the holder keeps the site | A short chapter by the survivors or their relief: losses, blame, new orders. The player is "an intruder", never named or described (lore check L14) |

A site still held by its builder in good condition has one chapter with a past part and a present part. Most sites the player meets will have one to three chapters.

#### What each transition does

| Transition | Adds | Keeps | Replaces | Removes |
|---|---|---|---|---|
| Takeover by force | The new holder's present layer. Its texts refer to the takeover: orders, a count, a boast or a report. One stance per older element (4.5). A fact: what was done with the dead | Structure and damage; secrets and sealed places with everything in them; terminal entries (stacked below); hidden slates; the builder's identity | Signs and wall writing (painted over, the old word still legible by stance); room uses (repurposed); keys and their hints; the boss | Bodies, blood and loose slates in rooms the holder uses; the old present layer's live behaviour; old key hints |
| Moving in | The newcomers' layer, with at least one **misreading**: a belief about the old traces that the facts contradict | Everything, aged | Nothing by intent; things moved, opened, burned for warmth | What they looted |
| Evacuation | The "last night" layer: packed and unpacked things, a list of what to leave, an authority notice with a date | Everything; the site is left tidy | | Valuables, people |
| Homecoming | What is missing, what was done to the place, who did not come back; repairs begun by hand | The site's older layers | The occupier's signs | The occupier's layer, except one or two things kept on purpose |
| Damage | The damaged sections' own state; a chapter about the event; wounded and dead by the corpse rule (the event case while fresh, then cleared) | Everything else | Light states; uses of rooms that are cut off | Access to cut-off rooms, which become sealed places and keep their contents |
| Repair begins | Crews, work vignettes, and a log of **what they found** in the damaged sections. An old sealed place opened by the damage is the best find | The holder's present layer | Barricades by scaffolding | Rubble, in the order the layout plan fixes |
| Repair ends | One closing entry. A cover plate or a patch where the damage was | | Work lights by the holder's palette | The repair layer |
| Abandonment | The "last day" layer; dust begins | Everything | | The living |
| Ruin | Ageing by the table of 4.8; creatures; a collapse | Structure, bones, hidden things | Fresh by dried, dusty by bones | Loose texts in open rooms |
| The player's assault | Losses named by the survivors; a changed posture | Everything | The boss, by a successor the papers name | The dead, at the next clean-up |

Sub-beats run on the war layer's clock. A repair chapter has an entry at its start, one near the middle, and one at the end. Which of them exist is decided by `repair_done` when the part is brought up to date, never while the player is there.

#### Fading

| Level | Chapter | How it is told |
|---|---|---|
| 0 | The present | Live behaviour, texts, vignettes |
| 1 | The one before | Stances, stacked terminal entries, one or two kept texts, things in sealed and secret places |
| 2 | Two back | At most two traces in rooms in use, and whatever sealed and secret places hold |
| 3 | Older | One trace, and whatever a secret holds. The chapter record may be dropped once nothing of it remains |

Never faded below level 2: the **builder's identity** (the kit, a name plate, the purpose of the place), and anything in a secret or sealed place until the player or a repair opens it. A long history therefore reads like a real building: who built it, who had it last, who has it now, and one thing nobody alive knows about.

#### Continuity: who can appear again

marth's rulings, encoded:

1. **Those who lose a site by force are dead.** Every named person of the losing garrison gets the fate "dead" at a takeover by force. Their bodies follow 4.4.
2. **A survivor is the rare exception.** At most one named person of the losers survives a takeover, with a chance of 10% a takeover (first value). The survivor's fate is one of: captive of the new holder (story kind "prisoner"), in hiding on the site ("survivor"), fled, or turned (works for the new holder; the sample site in `samples.md` is this case, by a deal). A survivor is always part of the new chapter's story, never a background extra.
3. **The dead stay dead.** A dead person never appears alive, writes no later text, and is never "seen". Later chapters may speak of them only through people entitled to (rules 4 and 5) or through what they left.
4. **Only the same faction, on recapture, brings people who knew them.** When the faction of an earlier chapter holds the site again, the new garrison may include one or two people with a "knew" link to one dead person of that earlier chapter. Their texts and behaviour may show grief, revenge, the search for remains, or the search for a thing the dead person had. A different faction has no such people; it has stances.
5. **What the link is depends on the kind of faction.** Among soldiers and outlaws the link is service: a comrade, or the commander who sent them. Family is unlikely there but possible. Civilian, settler and corporate holders have family more often. Weights (percent, first values; a column `knew_weights` in the faction table):

| Holder kind | Comrade or co-worker | Commander, captain, manager who sent them | Friend | Relative | Partner | Rival or creditor |
|---|---|---|---|---|---|---|
| Militant authority: UC military, SysDef, Vanguard, Freestar Rangers and militia | 50 | 30 | 12 | 3 | 2 | 3 |
| Militant outlaw: Crimson Fleet, Ecliptic, Spacers, zealots, the First, Terran Armada | 45 | 20 | 10 | 3 | 4 | 18 |
| Corporate | 45 | 25 | 10 | 8 | 7 | 5 |
| Civilian and settler | 25 | 5 | 15 | 38 | 14 | 3 |

6. **They know only what they could know.** A person with a "knew" link knows the dead person's name, role and character, and any fact that a surviving trace or text makes readable. They do not know how the death happened unless a trace says so. "Recovering the remains" uses the stored fact of what the holder in between did with the bodies: shipped out by the UC, buried by Rangers, dumped by pirates, burned by zealots. A grief text that asks where she lies is only written when the answer is in the model.
7. **Evacuated civilians are alive.** An evacuation (rule W1) is not a defeat: its people have the fate "evacuated". At a homecoming the same named people may return, at most once in a site's history, and the story is about what changed while they were gone. This is the one case where earlier named people come back, and it follows from marth's rule that civilians are evacuated, not killed (decision S20 confirms or forbids it).
8. **People who left by choice do not return.** The cast of a failed venture or an abandonment is alive elsewhere and gone.
9. **Within one holder's time, people persist.** Across damage, repair and the player's assault, the same boss and named garrison continue until the model kills them. A boss the player killed is dead in every later chapter; the successor's papers say so.
10. **Consequences carry over.** A stash emptied stays empty. A sealed room opened stays open. A wall word painted over stays under the paint. A fact once in the table is never changed, only added to.

#### What is stored, and what it costs

Chapters do not change once created, so they are written to an append-only side file of the campaign, like layouts (`PLAN-PROCGEN.md` 5.3). Saves of one campaign can diverge, so a chapter is keyed by the site identity and a **chain hash**: the hash of the previous chain hash, the transition kind, the new holder and the day. Each save stores only where its own history stands.

| Record | Where | Content | Size |
|---|---|---|---|
| Chapter | Side file `stories.lsl`, append-only | Kind, holder, outcome (forced, evacuated, withdrew, abandoned, deal), day, seed, schema and variant, library revision, link to the earlier chapter it refers to; for each bound role the room and slot; for each text its id and variation values; the fact of what was done with the dead | About 16 bytes fixed, 2 a bound role, 3 a text: 50 to 70 bytes |
| Cast | Side file, with the chapter | Per named person: name ids, role, fate, the chapter and person they knew | 6 bytes a person, 3 to 6 people a chapter |
| Facts | Side file, with the chapter | Typed facts added by this chapter | 4 bytes a fact, 4 to 12 a chapter |
| Story state | Per save, beside `SITS` | Chain hash, chapter count, event bits of the present chapter (two an event), fate changes made in play (the boss or the captive killed or freed by the player) | 8 to 10 bytes a site |

A typical site (two chapters) costs about 200 bytes in the side file; a site with a long history (six chapters) about 600. At 2,000 sites: 0.4 to 1.2 MB in the side file, written once per chapter, and about 20 KB in each save. No text is stored anywhere.

#### When it applies

- **Decided** when the war layer acts, loaded or not: the chapter is rolled and written at once. This is step 1 of the layout plan's holder change.
- **Shown** by the same rule as the takeover clean-up: a part is brought up to date only when the player is not present in it, and for a change of holder only after 24 game hours. A change of condition waits only for the player's absence. The story therefore never changes in view, and a save made inside a site loads exactly as saved.
- **Bodies without a takeover.** After the player's assault or a damage event, the holder clears its own dead by the same rule as a takeover: the player away, and 24 game hours passed. Until then the bodies are the player's doing or the event's (cases 4 and 5 of the corpse rule), and the survivors are alert, not calm.
- **A slate in the player's inventory** keeps its text for ever (6.4).
- **Lite** (the certified-seed release) needs nothing more: chapters are bound at run time from the stored layout, and the offline certifier only has to prove that every certified layout can bind at least one set for each kind of holder and condition (section 5.7).

#### Determinism

The chapter seed is `H(site identity, chain hash, campaign id)`. Everything else follows from the stored layout, the stored earlier chapters, and the frozen library. Two saves with the same history get the same chapters; a different history gets a different chain hash and its own chapters.

#### Checks on chapters

| Id | Check |
|---|---|
| CV1 | No contradiction between chapters: the fact table is append-only and typed; a new chapter may add facts and beliefs, never change a fact (MV1 across chapters) |
| CV2 | The newest chapter agrees with `SITS`: its holder, condition, damaged sections and force are the stored ones |
| CV3 | Fading is monotonic: an element shown at level n is never shown more fully later; an element removed never returns |
| CV4 | Every reference from a chapter to an earlier one resolves: the person, trace or text it speaks of exists in the stored earlier chapter, and what it says about it is in the fact table |
| CV5 | Time order across chapters: days rise; ages of old traces grow by the days passed; a text of chapter n is not dated after chapter n+1 began |
| CV6 | Distance over the evolving story (4.12): no schema, variant or text unit repeats within the site; the site's weighted signature keeps its distance in scope |
| CV7 | Slot capacity: no slot holds two chapters' elements, except terminals and walls (R10); the count of older traces in rooms in use is within the fade table |
| CV8 | The story sheet of the site can be rebuilt from the stored records alone, and equals the one built when the chapter was rolled |
| CC1 | Nobody with the fate "dead" is placed alive, authors a later text, or is reported seen |
| CC2 | After a takeover by force, every named loser is dead, except at most one survivor, whose fate is one of the four allowed and who has a role in the new chapter |
| CC3 | A "knew" link exists only when the present holder's faction equals the faction of the linked person's chapter; at most two such links a chapter; the link kind was drawn with the faction's weights |
| CC4 | A linked person's texts state only: the relationship, the dead person's name and role, and facts a surviving trace or the fact table's "what was done with the dead" supports |
| CC5 | The same person returns alive only with the fate "evacuated" (homecoming) or "fled" (survivor), at most once in a site's history |
| CC6 | Within one holder's time the named garrison is the same set of people, minus the dead |
| CC7 | Rule W4 over a campaign: among militant holders, relatives are at most 5% of "knew" links (a statistics check in the tools) |

#### One site through five chapters (illustration)

The G0 industrial outpost of the layout plan, twelve rooms, one secret gallery below. The first chapter is the story of `samples.md` in the variant where nobody stayed.

| # | Chapter | What it adds | What is left of the older ones |
|---|---|---|---|
| 1 | Founding: a miners' co-operative, zone at peace. Kind: failed venture with a vote | Shift notes, a meeting record, a maintenance log with a warning, a hidden note that tells the truth about the assay; the truth itself in the secret gallery | |
| 2 | Moving in: Crimson Fleet finds the place empty | A captain's standing orders, a crew's split list, knives in the notice board; the lower hatch declared "bad air" (a misreading) | The co-op's name plate, its terminal entries below the captain's, the hidden note, the gallery untouched |
| 3 | Damage: SysDef raids and is driven off | A breached store wall; a tally of the dead on the mess wall; new orders | As before; one co-op trace left |
| 4 | Takeover by force: the UC holds it, being repaired | An incident report that counts the pirates' dead and lists "one hatch, not opened, structural"; crews at the breach; a bored sentry's letter | The Fleet: a flag taken down and filed as evidence, paint under the stencils, the captain's terminal entries archived. The co-op: the name plate |
| 5 | Recapture by the Fleet | A boatswain who served under the dead captain; a note that the captain lies in a UC morgue three systems off; the search for her strongbox; a wall word over the UC stencil | The UC: the report, left on the terminal and annotated. The co-op: the name plate, and the gallery, which still nobody has opened |

Through all five the secret gallery keeps chapter 1's payoff for the player who looks.

### 4.15 How much story a site gets

| Depth | What it is | Texts | Rooms | Cost in library content |
|---|---|---|---|---|
| D1 Trace | One vignette, no text | 0 | 1 | Vignettes only |
| D2 Anecdote | One or two texts and a vignette: a small joke, a quarrel, a wish | 1 to 2 | 1 to 2 | Small sets |
| D3 Story set | A full story by the rules of 4.7: hook, clues, reveal, payoff | 3 to 5 | 3 to 6 | The main library |
| D4 Site story | A story that uses the whole site: the gates, the boss, the secret, the way down | 6 to 10 | Most | Few, large, hand-finished sets |
| D5 Thread | A story whose second half lies at another site of the same planet or system | 1 to 2 a site | | Needs a cross-site ledger (decision S13) |

| Size (rooms) | Present chapter | Older chapters together | Background |
|---|---|---|---|
| Outpost (10 to 14) | One D3, or two D2 | One D3 or D2, mostly in secret and sealed places | Traces in every empty room |
| Facility (18 to 34) | One D3 and two D2, or one D4 | One or two D3 | Traces; functional texts |
| Complex (38 to 55) | One D4 and one D3 | Two D3 | Traces; functional texts |
| Ultra (60 to 90) | One D4 across the load edge, whose reason is the story's reason, and two D3 | Two or three D3 | Traces; functional texts |

This matches the layout plan's rule of one story set per six rooms or more and one to three sets a site, read as: sets of the present chapter plus sets of older chapters.

---

## 5. Text generation

### 5.1 What the text has to do

1. Sound like the faction and the person who wrote it (section 3), and carry an arc: at least a want, a turn and an end (2.9).
2. Agree with the site: name people who are cast, things that are placed, rooms that exist (4.7 rule R5).
3. Agree with the state: exist only while its condition holds; refer to earlier chapters correctly (4.11, 4.14).
4. Be the same on every machine and after every update (4.13).
5. Not repeat within the scope (4.12).
6. Be original: nothing from any Bethesda game (5.4).
7. Be translatable, or at least not block translation (Starfield ships text in nine languages; DATA).
8. Be small on disk.

### 5.2 Options

| | Option | How it works | Quality | Variety | Effort | Size | Translation | Risks | Lite |
|---|---|---|---|---|---|---|---|---|---|
| A | **Run-time fragment grammar** | Sentences are assembled in the game from fragments and fillers. Vanilla's generic derelict ships do this with 41 fragments (6.3) | Lowest. An arc needs sentences that depend on each other: a callback, an irony, a voice that changes. Fragments carry none of these except by luck. Vanilla's own assembled system is marked 3.0 against 3.75 for its whole authored sets (6.3) | Huge in count, small to the eye: the outputs differ in detail and read alike | 3 to 5 weeks for grammar, fragments and a sampler | 0.1 to 0.2 MB | Worst: assembly breaks on gender, case and word order | Slips that no offline gate can list, because the outputs cannot all be enumerated | Fits |
| B | **Library of fixed texts** | Every story set is written offline, whole, with fixed names. One record a text | High per text: every word chosen and gated | The library's size | 1,000 sets is about 330,000 words to draft, gate and sample | About 3 MB a language per 1,000 sets | Plain: whole texts | Cannot name the site's cast or point at its rooms, so the tie to the room is weak; cannot refer to an earlier chapter's people. Fails 5.1 points 2 and 3 | Fits |
| C | **Authored sets with variation points** | As B, but each text has marked points filled at run time from the story model: names, counts, dates, a room word, a key place, a prop. Each set is written together with its staging and with what remains of it after a takeover | High: as B, and the room pays the text off by construction | The library's size times the casting | B plus about a quarter for designing and testing the points | As B | Workable: points are limited to names, numbers, dates and closed word lists that carry their forms per language | A point used wrongly (article, plural, pronoun). Met by gating every text with every legal value offline | Fits |
| D | **Document templates** | Templates per kind of document (incident report, invoice, shift list) with many points and conditional sentences, filled from the story model | Medium. Coherent, but the sentences serve many stories, so the voice is thin. Right where the form is the voice | High in structure, medium to the eye | 6 to 10 weeks for about 60 templates in six voices and a full test harness | 0.3 MB | Hard: conditional sentences | Reads as forms if used for everything | Fits |
| E | **A language model in the game** | A local model or a network call writes text during play | Possibly high, never known in advance | Unlimited | Large | Gigabytes, or a network dependency | Any language the model has | Not deterministic; cannot be gated for originality, lore or tone before the player reads it; cost, delay, privacy | No |
| F | **A model at install time** | The library is written on the player's machine once | As E | As E | Large | As E | As E | As E, once per install | No |
| G | **Hand-finished signature sets** | A small number of sets written or closely edited by a person: the site stories (D4), and the gold set that anchors style and judging | Highest | Small | Half a day to a day a set; 40 sets is 4 to 8 weeks of a writer, or 2 to 3 hours a set when editing a strong draft | Negligible | Plain | Time | Fits |

Two things I found that the brief did not list:
- **Write each story with its afterlife.** A set is not only its texts. It carries its vignettes, its "remains" (what is left at fade level 1, 2 and 3), and the points later chapters may hold on to: who died where, what was hidden, what a stranger would misread. Without this, evolution (4.14) cannot be good, because the later chapter would have nothing specific to answer.
- **Response units.** Texts of later chapters that answer an earlier one are a library of their own: the successor's terminal entry, the repair crew's find, the grief note of someone who knew the dead, the squatters' misreading. They are written per faction voice and per situation (by stance, by what was done with the dead, by the kind of link), with points for the earlier chapter's facts. They are option C in its most parametric form, and they are what makes a history read as one story.

### 5.3 Ranking and recommendation

By quality first, then stability:

1. **C with G on top.** Authored sets with variation points and afterlife, response units, and a hand-finished gold tier of about 40 sets. Meets all eight requirements.
2. **C alone.** The same without the gold tier. Cheaper; the judging panel then has no fixed anchor of our own.
3. **D** as a component inside C, for institutional documents only: the form with one human aside (2.6).
4. **A** for functional texts only: signs, labels, manifests, shift lists, wall words, status lines.
5. **B.** Simple, but it cannot name the cast or answer an earlier chapter.
6. **E, F.** Not recommended: nothing a player reads would have been checked.

Recommendation: 1, with D and A in the roles named (decision S2).

### 5.4 The originality gate

The mod is public and MIT-licensed, so nothing from any Bethesda game may ship. Three gates, all run offline on every text with every legal value of its points.

**Word-run gate (built and calibrated, DATA).** `k_gate.py` holds a hashed index of every run of 4 to 10 words in all texts and all dialogue of the five games (5.9 million words). For a candidate text it reports the share of its 5-word runs found in the index and the longest shared run.

Calibration: each game's site texts were scored against the index of the other four games. These are texts that certainly do not copy each other, so their scores show what ordinary English in this genre shares by chance.

| | Typical | 95th percentile | 99th percentile | Highest |
|---|---|---|---|---|
| Share of 5-word runs also found elsewhere | 2 to 3% | 8 to 9% | 12 to 14% | |
| Share of 8-word runs | 0 | 0 | 1 to 2% | |
| Longest shared run, words | 5 | 7 to 8 | 9 | 10 to 18 (stock phrases, quoted verse) |

Thresholds: **no shared run of 8 words or more; at most 8% of 5-word runs shared.** Every shared run of 6 or 7 words is listed for a person to look at. A text that fails is rewritten, not excused.

Results: the six samples in `samples.md` share no run of 6 words or more. Four share no 5-word run; two share one or two everyday 5-word runs (under 1%). Six phrases were reworded after a first run to get there. This document was run through the same gate (7.4).

**Name gate.** `k_names.py`: no cast name equals a vanilla character's name; no generated site name equals a vanilla location; setting names come from the whitelist (3.4).

**Retelling gate.** Word runs do not catch a plot retold in new words. Two measures: the drafting model never sees game text (5.6), and the judges get a list of the corpus's best-known plots, described in our own words, with the instruction to flag any set that retells one. A flagged set is dropped. Using a **device** (split mailboxes, a voice that decays) is craft and is allowed; reusing a **plot with its particulars** is not.

What the gates cannot prove: that no phrase resembles some text outside the five games. The gate's index can be widened whenever more games are installed.

### 5.5 How large the library must be

A story set averages about 330 words in 4 to 5 texts (the corpus median is 268 words in 3 to 4 texts; ours carry a fourth beat). A site uses about 1.5 sets (present and older chapters).

| Library | Text | What it allows | Effort |
|---|---|---|---|
| 300 sets | 100,000 words | Lite. The scope must shrink to the same planet and the 100 most recent sites, or one site in five falls back to anecdotes | Pilot plus 2 to 3 weeks |
| 600 to 1,000 sets | 200,000 to 330,000 words | The full distance rule (same planet and 200 most recent). In a 2,000-site campaign a set returns three to five times, never close together | 5 to 8 weeks |
| 3,000 sets | 1 million words | No set is seen twice in a 2,000-site campaign | Months; review by sampling only |

Plus, in every case: about 300 response units, about 150 functional templates, about 150 vignettes with their states, and name lists (about 600 given and 1,200 family names). The "once a planet" rule (4.12) needs at least three sets in every cell of kind by holder kind that is weighted 2 or 3 in the matrix of 4.6: 71 cells, and one or two for the 34 cells weighted 1: so 300 sets is the floor.

For scale: vanilla Starfield has 1,368 book records, 501 terminals and 974 terminal menus (DATA).

### 5.6 How the library is made

1. **Schemas.** For each kind (4.6), several schemas: beats, roles, the turn, the reveal, the payoff vignette, the devices used (2.6), allowed holders, the variation points, the afterlife. One line each; marth can read the whole list in an hour. This is where the corpus patterns enter.
2. **Drafting.** A model writes each set from its schema, the faction's style guide (section 3: numbers and descriptions, no quotations) and our own gold samples. **No game text is in the drafting context.**
3. **Automatic gates,** on every text with every legal value: originality (5.4), lore (3.7), style bands, structure (beats present, levels rise, the callback exists, the payoff names a vignette that exists), state (every present-tense claim is bound to the model), length.
4. **Blind judging.** Model readers mark each set with the rubric used on the corpus, mixed blind with vanilla story sheets. A set is kept at mark 4 or 5 from two of three judges. The corpus baseline (Starfield 3.45, Fallout 4 3.73) makes the marks comparable.
5. **marth's sample.** A stratified sample (by kind, faction and judge mark), 5 to 10% of the sets, marked good or bad with a reason. Thresholds and schemas are tuned until the sample passes at the agreed rate (decision S5). Systematic faults go back to step 1.
6. **Freeze.** Ids are assigned and never reused; the set is compiled to records and string tables for the chosen engine route (6.4).

Audio logs: the same content is delivered as a transcript on a slate or terminal until a voice exists (4.10 tier T4, decision S12).

### 5.7 Lite

Lite ships a table of certified layout seeds. The story layer adds to it:
- The library (300 sets or more), about 1 to 3 MB a language.
- The story core in the DLL. Stories are bound at run time in Lite too, because holders change during play and chapters cannot be known offline.
- One more offline certificate per seed: every certified layout must be able to bind at least one story set of depth D3 for each holder kind and condition, and pass every check of 4.11. Seeds that cannot are not certified. The certifier already runs the layout through all its states, so this is one more pass.

### 5.8 One library entry, as data

To make "a set with its afterlife" concrete, here is the shape of one entry, using the story of `samples.md` (the first set of the gold tier). The texts themselves are in that file.

| Part | Content |
|---|---|
| Kind, schema, variant | Failed venture; "the vote"; variant "one of them stayed" |
| Allowed | Builder: civilian or corporate, industrial site. Told as past under any later holder, or as present under the builder |
| Roles | Technician (knows the truth), secretary (keeps the minutes, and is the technician's addressee), dissenter, four more members named in the vote; for the variant, the new holder's captain |
| Facts | The money ran out. The members voted to sell the ship's drive. The ore is real and is stacked below. The assay on the terminal is false, and the technician wrote it. The members left alive; the technician stayed, by a deal |
| Beats and levels | Decision (level 1) in the minutes; ordinary work, omen and escalation (1) in the maintenance log; the new holder's orders (2: something below is shut, and the reason given is wrong); turn and reveal (3) in the hidden note; the payoff is the lower gallery |
| Texts | Minutes: slate on the `board` slot of the hall. Maintenance log: terminal entry in the control room. Orders: the new holder's entry on the hall terminal. Recording of the deal: on a `desk` slot in the workshop. Hidden note: slate in a `hidden` slot under the writer's own bunk, because it was never sent (rule R4). Variation points: names, the vote count, the date, the machine's number, the key place |
| Callback | The standing instruction of the maintenance log returns as the last line of the hidden note |
| Vignettes | Packed up (the bunks, one still made); an empty cradle where the drive stood; the machine kept running; a stash (the gallery, in the secret) |
| Key hint | The hidden note names where the hatch key is; the prop it names is placed in the hall (R6) |
| Live | The technician at the machine, in a repair pose, no one's enemy; a guard who watches her; one occupant studying the hatch |
| Afterlife | Level 1: the terminal entries, the sign, the hidden note (hidden slates stay), the gallery (secret). Level 2: the sign and the gallery. Level 3: the gallery |
| What a stranger would misread | The hatch marked as bad air; the "dry hole" |
| Hooks for later chapters | A repair crew finds the hatch and logs it unopened, or opens it. A later holder's stance to the technician, if she lives. A reader of the note may look for the addressee: a thread to another site (D5) |
| Checks at build time | Every text gated with every legal name, count and key place; levels rise along every legal binding; the callback present; the payoff vignette exists in every module that offers a secret |

---

## 6. Engine facts

### 6.1 How Starfield shows text (DATA)

| Carrier | Records | Notes |
|---|---|---|
| Slate, note, book | `BOOK`; the text is the localised `DESC` string | 1,368 in vanilla, 684 of them with the data slate model. The same record type serves books and magazines |
| Terminal | `TERM` (the object) points to a root `TMLM` (terminal menu). A menu has body texts (`BTXT`) and items (`ITXT`, shown text `UNAM`); an item shows text or opens another `TMLM` | 501 `TERM`, 974 `TMLM`, 3,088 entries |
| Audio log | `BOOK` of type 3 that starts a scene; the lines are `INFO` records with voice files. There is no page text | 187; a new one needs voice or silent lines (probe P-S9) |
| Message | `MESG`: pop-ups, and short strings used as replacement values | 2,671 |

Text lives in string tables beside the plugin when the plugin is flagged as localised; that is how the nine vanilla languages are shipped.

### 6.2 Text replacement at run time (READ)

Starfield.exe 1.16.244.0. Addresses are RVAs; ids are address-library ids.

- **Tags.** The exe registers these tag words as fixed strings: `Alias`, `Global`, `Relationship`, `Player`, `CurrentName`, `Token`, `Value`, `ValueInt`, `BaseName`, `Pronoun`, `PronounObj`, `PronounPos`, `PronounPosObj`, `PronounRef`, `PronounInt`, `Sex`, `Race`, `RacePlural`, `ShortName`, `PluralName`, and a `Cap` suffix for capitals. A tag is written `<Word.Field=Label>` in the text.
- **One function replaces tags for all three text screens:** 0x54E640 (id 45598). Its first argument is the reference's `ExtraTextDisplayData` (extra type 0x96, 0x50 bytes), its second the text. If the extra data has an owner quest (offset 0x30), alias tags are resolved through 0xCA6EA0 (id 67657); then `Token` tags are resolved by 0x55E680 (id 45755) from two maps stored in the extra data (offsets 0x38 and 0x40): label to number, and label to form.
- **Its callers:** the data slate menu (`DataSlateMenu`, through 0x15E2A80 id 91533 and 0x15E3270 id 91534, which calls it twice), the book menu (`BookMenu`, through 0x1E9DCF0 id 113534), and the terminal menu (`Terminal::GenesisTerminalMenu`, through 0x16F8A70 id 95326). The data slate path skips replacement when the reference has no extra data.
- **How a token resolves:** 0x54D510 (id 45593) looks the label up. A number is printed as an integer or with two decimals. A form is asked for the named field (`Name`, `Title`, ...) through a virtual function at vtable offset 0x240; `TESNPC` and `TESGlobal` have their own versions (pronouns, numbers).
- **How the pairs get there:** the Papyrus natives `ObjectReference.AddTextReplacementData(label, form)` (0x20684D0, id 118228) and `AddTextReplacementValue(label, number)` (0x2068790, id 118230) find or create the extra data (0x543120, id 45389) and add a pair (0x54E980, id 45600). A plugin can call the same engine functions directly.
- **Terminals have a second mechanism:** the `TerminalMenu` script type has `AddDynamicMenuItem`, `AddDynamicBodyTextItem(terminal reference, template index, item id, replacement forms)` and the matching `ClearDynamic...` functions, backed by the extra data types `ExtraTerminalMenuMenuItems` and `ExtraTerminalMenuBodyTextItems` (RTTI names). A menu can therefore hold body-text templates that are shown per terminal reference.

**What vanilla does with it (DATA).** 272 texts in 143 records carry tags: `Alias=` 200 uses, `Token.Name=` 68, `Token.Value=` 61, `Token.Title=` 58, `Alias.CurrentName=` 52, `Token.ValueInt=` 45, `Global=` 42. Slates with per-copy text exist in the base game: the treasure maps `SQ_TreasureMap_Created_*`, the parents' notes `Trait_KidStuff_Note01` and `02`, `RAD06_DeliveryInvoice`, `FFConstantR02_Slate`.

**Answer to the brief's question.** Text cannot be set freely per reference by any vanilla means found. A reference shows the text of its base record, with tags replaced from data stored on that reference. So: one record per distinct text; names, numbers and short fragments can differ per copy.

### 6.3 Vanilla's own procedural story systems (DATA)

| System | Material | How it varies |
|---|---|---|
| Generic derelict ships (`SE_GenericDerelict_*`) | 100 slates (five alternatives for each of eight hazards, 46 crew notes, 14 item notes), 11 terminal menus with 168 entries, 18 globals for ship type, crew type, hazard and its cause; 11,800 words | Globals pick the hazard and crew type, and conditions on them pick slates and entries. The crew terminal is titled with a dead crew member's name (`Alias.CurrentName`), and its entries carry `Token.Name=MiscText..` tags that the script `SE_DerelictTextReplacementScript` fills, when the terminal is opened, with random picks from 41 fragments (`BE_Derelict_MiscText*`, at most 114 characters) and random numbers |
| Civilian outpost stories (`OE_Civilians_Story_*`) | Ten authored sets for colonists, miners, scientists and workers: 14 slates and 14 terminal menus, 80 texts, 7,600 words | One set is dropped into a generated civilian outpost. No replacement |
| Story slots (`LocStory*`) | Five pack-ins (mystery, reserved room, shipwreck, artifact room, eavesdrop) with 50 location reference types: corpse, wounded and captive markers, a clue marker, a terminal, a container and a door with keys | Slots are filled by quests. The generic terminal texts are placeholders (160 words in all) |

**How good they are (CODED, one reader, same rubric as section 2).** These texts are placed at run time, so they were not in the site packs; they were read separately (`f_procpacks.py`).

| | Stories | Mean mark | Marked 5 / 4 / 3 / 2 | Notes |
|---|---|---|---|---|
| Civilian outpost sets: whole authored stories | 12 in 10 sets | 3.75 | 2 / 6 / 3 / 1 | A callback in 10 of 12. The two best: a child's pirate game with a real chest at the end, and a dull assignment that turns out to be a test. The flattest is a list of planet reports, one of which contradicts its planet |
| Derelict ships: material picked by conditions, with fragments filled in | 38 story units in 8 pools | 3.0 | 0 / 7 / 24 / 7 | A typical ship as a player meets it: mark 3, about five beats. Cause, hazard and deaths agree, so the disaster is clear. But the crew are nameless, the notes ignore the events, and the alternatives reword each other. The filled-in fragments: 2 of 5; they fit the grammar and add stock worry |

The same studio, in the same game, gets 3.75 from whole authored sets and 3.0 from assembled material. The reader's three lessons match section 2.9: start from someone's choice or secret, not from a hazard; share names, objects and numbers across texts and let the reader make the join, varying whole linked sets, not filler sentences; end at something physical.


### 6.4 Ways to deliver our text

| | Route | How | Records for a library of 1,000 sets | Engine risk | Limits |
|---|---|---|---|---|---|
| E1 | **One record per text, no tags** | Every text is a `BOOK` or a `TMLM` entry in our plugin. The generator places a reference to it | About 2,900 `BOOK`, 800 `TMLM` and as many `TERM`, 450 more for response units and functional texts: 4,500 to 6,500 records. Plugin about 1.5 MB, strings about 2 MB a language | None: this is what every quest mod does | Names and numbers are fixed in the text. Each set would be pre-cast offline in a few variants. A later chapter cannot name an earlier chapter's people; it can only say "the captain" |
| E2 | **Records with vanilla tags** | As E1, but texts carry `<Token.Name=...>` and `<Token.ValueInt=...>` tags. When a slate or terminal is placed, the DLL attaches the label-to-form and label-to-number pairs to that reference through the engine's own functions (6.2). Names are small forms of ours (about 1,800 `MESG` records for given and family names) | As E1, plus the name forms | Low: no hook; the same data path vanilla's treasure maps and derelict terminals use. Needs probes P-S1 to P-S3 | Fragments are limited to what a form's name can hold (vanilla's longest is 114 characters; the real limit is probe P-S2). Whole texts still need a record each |
| E3 | **Our own text store, one hook** | A few carrier records (one slate, one generic terminal). The DLL hooks the replacement function 0x54E640 and, for references that carry our marker pair, swaps in the whole text from our own file | About 10 records, plus a text file of 2 to 3 MB a language outside the plugin | Medium: one hook on a function three menus share; tier A work. Probe P-S4 | None on text. Needs our own file format per language; translation tools for plugins would not see the text |

All three keep the library as frozen, id-addressed data, so the story core does not care which is used.

**Recommendation (decision S3).** Build the library for **E2**. It is E1 with tags, so a text without tags works unchanged, and it gives per-copy names and numbers, which the evolving story needs (4.14: a note that names the dead captain). If probes P-S1 to P-S3 fail, fall back to E1 with pre-cast variants and role words instead of names across chapters. Keep **E3** as the scale-out route: it becomes worthwhile above about 20,000 text records, or if marth wants texts to change without a plugin update.

**A slate in the player's inventory.** Under E1 and E2 a picked-up slate is an ordinary item of a record in our plugin. It keeps its text after the site has moved on, and after an uninstall it disappears with the plugin like any mod item. Under E2 the pairs travel with the item's extra data; whether they survive stacking, dropping and a save is probe P-S3. Vanilla's treasure-map slates depend on the same behaviour.

**Terminals and the object pool.** `PLAN-PROCGEN.md` 7.4 pools interactive objects per lot. A pooled terminal has one base `TERM`, so its content must come from the per-reference mechanism: dynamic menu items and body-text templates (6.2), or E3. A terminal created per site can have its own `TERM`. Which of the two the story terminal uses is probe P-S5 and a point to settle with the layout plan.

### 6.5 Staging: what is known and what is not

| Need | Known (DATA, READ) | Not known |
|---|---|---|
| A posed body | Vanilla places dead actors as references flagged dead, some posed in furniture; forms `Loot_Corpse_*` in three ages; scripts `HavokCorpseOnLoad`, `CCT_PlaceCorpseFurnitureEffectScript`; a spell and effect named `CCT_PlaceCorpseFurniture` | Whether a body created at run time keeps its pose, survives the engine's corpse clean-up, and stays through save and load (P-S8) |
| Blood, scorch, wall letters | All are projected-decal base forms (`PDCL`) placed as references | Whether a decal reference created at run time projects correctly on kit walls, and its cost (P-S7) |
| A name on a thing or a person | The display-name getter 0x54E020 (id 45595) reads the same extra data as the text replacement | Whether a name set natively shows on the HUD for actors, bodies and containers and is saved (P-S10) |
| The living in poses | 1,036 furniture forms; vanilla packages use them by keyword and link | Whether actors we place take furniture we create at run time without authored packages (P-S11) |
| Talk between two occupants | The eavesdrop template and ten generic scenes | Whether those scenes fire for actors we spawn, by alias fill at run time (P-S12) |
| Reaction to bodies | "Notice corpse" lines exist | Whether calm actors react to set-dressing bodies near them (P-S13) |
| A slate lying on a desk | `BOOK` items are ordinary physics objects in vanilla | Whether an item created at run time rests where placed or needs its motion frozen (P-S6) |

### 6.6 Probes

In-game probes for the layout plan's probe build (its stage G1). None is needed for the offline prototype of section 7.

| Id | Question | Gates |
|---|---|---|
| P-S1 | Attach a label-to-form pair natively to a placed slate with a `<Token.Name=...>` tag: does the slate show the form's name, in the world and from the inventory? | E2 |
| P-S2 | Limits: longest name a form may carry; newlines in it; how many tags one text may hold; nested tags | E2 fragments |
| P-S3 | Do the pairs survive pick-up, stacking with a second copy that has other pairs, dropping, save and load, and cell reset? | E2; the player's slates |
| P-S4 | A hook at 0x54E640: is it reached for slates, books and terminals alike; is the text buffer ours to replace; is there a second copy of the function inlined elsewhere? | E3 |
| P-S5 | A generic terminal: can items and body texts be added and removed per reference at run time, and unused items hidden, for pooled terminals? | Story terminals with the object pool |
| P-S6 | A slate created at run time on a desk slot: does it rest, and survive cell unload? | All slates |
| P-S7 | Letter decals and blood decals created at run time on kit walls and floors | Wall writing, trails (decision S14) |
| P-S8 | A dead actor created at run time: pose, persistence, the engine's clean-up of bodies, removal at a takeover | Every story with bodies |
| P-S9 | An audio log whose lines have no voice file: does it play as subtitles, or break? | Tier T4(a) only |
| P-S10 | A display name set natively on an actor, a body, a container: shown, saved, removed cleanly? | Named boss, named remains (T1) |
| P-S11 | Actors we place using furniture markers we place, by link or keyword, without new packages | Tier T1 |
| P-S12 | The eavesdrop template and the generic two-person scenes with actors we spawn | Tier T3 |
| P-S13 | Do calm actors detect and react to a set-dressing body in or near their room? At what distance? | The corpse rule's margin; tier T1 |

---

## 7. Prototype, gates and decisions

### 7.1 What to build first: `storyx`, offline

Everything below runs offline, beside the layout prototype of `PLAN-PROCGEN.md` stage G0 (the small industrial outpost, twelve modules). It needs no game and no probe.

| Step | Build | Output |
|---|---|---|
| 1 | **The story core** in the layout core's language and style: model (4.3), timeline step, stances, binder (4.7), checks (4.11), distance (4.12), chapters (4.14). Input: a G0 layout and a scenario. Integer only | A library and a command-line tool |
| 2 | **A scenario matrix** in place of the war layer: builder (mining co-op, mining company, UC) by holder (builder, Crimson Fleet, Spacers, Ecliptic, UC, nobody) by condition (in use, damaged, being repaired, abandoned) by history (none, one takeover, recapture by the same faction, evacuation and homecoming) by zone (at peace, contested) | About 120 scenarios that are legal under rules W1 to W5 |
| 3 | **Five kinds for the past layer:** failed venture, ignored warning, skim, slow doom, the writer goes under. **Five for the present:** crew life, squatters, repair crew, prisoner or survivor, return. Three schemas each | 30 schemas |
| 4 | **A pilot library** by the pipeline of 5.6: 40 story sets, 40 response units, 30 vignettes with their stance states, name lists. The six samples in `samples.md` are the first set | The gold set |
| 5 | **Story sheets**: for each generated site one page, room by room in discovery order, with four lines a room: OLD (what remains of earlier chapters), NOW (the present holder's props and texts), LIVE (who is here doing what, which events are armed), FIND (what the player can take or learn). The texts follow in full. Sample 6 in `samples.md` shows the format | The review format |
| 6 | **The check report and the distance matrix** over 10,000 seeds for every scenario | Failure counts by check; fallback rates; the distribution of story distance |
| 7 | **The viewer** of the layout plan gets a story layer: slots coloured by chapter, the reveal path drawn on the walk graph | For marth |
| 8 | **The blind test**: 20 of our sheets and 20 sheets made the same way from vanilla Starfield sites (same format, names replaced), marked by model judges with the corpus rubric, and by marth | The first measured answer to "better than vanilla" |

Effort: steps 1, 2, 5 and 6 about three weeks of coding by the project's usual split (Fable plans, Opus codes, Opus reviews); steps 3 and 4 about two weeks, mostly writing and gating; steps 7 and 8 one week. The story core is tier A only where it touches the co-save and the side file.

### 7.2 Gates

| Gate | Must hold |
|---|---|
| G-S1 | Zero failures of any "must" check over 10,000 seeds in every scenario of the matrix |
| G-S2 | Fallback below D3 in at most 2% of sites with the pilot library and a scope of 40 sites; the reason logged for each |
| G-S3 | The same seed gives the same story sheet, byte for byte, on Linux, under Wine and as WebAssembly (the layout plan's golden test, extended) |
| G-S4 | Every library text passes the originality, name, lore and style gates with every legal value of its points |
| G-S5 | Blind test: our mean mark at least 3.9 and above the vanilla sheets' mean in the same test; no sheet of ours marked 2 or lower |
| G-S6 | marth's sample: at least 80% marked good, and no sheet with a contradiction between props, texts and the living (decision S5 sets the numbers) |
| G-S7 | Targets of 2.10 met over the 10,000 seeds: every story set has a reveal and a payoff; 60% have four beats or more; 80% a callback; 60% of bodies staged |
| G-S8 | Evolution: for each scenario with a history, the sheet after each transition passes CV1 to CV8 and CC1 to CC7, and a reader given the sheets in order can retell the site's history (judged, with marth's sample) |

### 7.3 Decisions for marth

| # | Decision | Options | Recommendation |
|---|---|---|---|
| S1 | How deep live storytelling goes (4.10) | T0 still life; T1 the living fit the story; T2 events, chosen one by one; T3 overheard vanilla talk; T4 new voiced lines | T0 and T1 for the first release with stories. T2 with three events first: the captive, alarm and lockdown, repair under way. T3 where free. T4 later |
| S2 | Where the text comes from (5.2) | A fragments at run time; B fixed library; C authored sets with variation points; D document templates; E, F a model at run time or install; G hand-finished sets | C with G on top; D for institutional forms; A for signs and labels only. Drafted by a model that never sees game text, gated, judged blind, sampled by marth |
| S3 | How text reaches the game (6.4) | E1 a record per text; E2 records with vanilla tags; E3 own store with one hook | E2, falling back to E1 if probes P-S1 to P-S3 fail; E3 kept for scale-out |
| S4 | Library size (5.5) | 300; 600 to 1,000; 3,000 sets | 300 for Lite with the smaller scope; grow to 1,000 for the full release |
| S5 | The review and its pass marks (5.6, 7.2) | Sample size 5% or 10%; pass at 80% or 90% good; who reads | marth reads 5% (at 300 sets: 15 sets, about an hour), pass at 80% good and zero contradictions; the blind test is a release gate |
| S6 | How strict the corpse rule is (4.5) | Strict as written; looser for outlaws (bodies left in used rooms for a day); stricter (no display even by pirates) | As written |
| S7 | How much history stays visible (4.14) | Builder plus the last one, two or three holders | Builder, the last two, and the present |
| S8 | The player's deeds in later chapters | Off; on, unnamed ("an intruder") | On, unnamed. It is the cheapest way for the world to notice the player |
| S9 | Survivors of a lost site (4.14 rule 2) | Never; 10% and at most one; more | 10%, at most one, always with a role |
| S10 | Names from the setting (3.4) | Factions, places and companies from a whitelist; canon characters by mention; none | Whitelist yes. Canon characters never, not even by mention |
| S11 | Tone limits (lore check L12) | A list of themes never generated | Never: sexual violence, harm to children shown or described, suicide shown as method, real-world politics or religion, slurs. Allowed with care: despair, addiction, cruelty by villains told from the victim's side. marth edits the list |
| S12 | Audio logs (5.6) | Transcripts on slates; human voice later for the gold set; synthetic voices | Transcripts now; human voice for a few signature logs later; no synthetic voices, and never a voice cloned from anyone |
| S13 | Threads across sites (4.15, D5) | Not now; design the ledger now and ship later; build now | Design now, ship after the first release. It doubles the checks (two sites' states must agree) |
| S14 | Wall writing by the generator (2.7, 4.8) | Yes, after probe P-S7; no | Yes. No vanilla procedural site has it, and it is the cheapest hook there is |
| S15 | Languages | English only; English first with a structure that allows translation; several at release | English first. Option C keeps translation possible; option A would not |
| S16 | New slot roles for modules (4.8) | Accept the twelve roles before modules are authored in number; keep the four of the layout plan | Accept. Retrofitting slots into finished modules costs far more |
| S17 | The tables that are judgement, not measurement | Kind by holder weights (4.6); stance defaults (4.5); the style guide rows for Ecliptic, the First, Trackers and the Armada (3.3) | marth reads and corrects them once; they are data |
| S18 | Generated site names | Sites keep generic names; D3 and D4 sites get a name from our lists that the texts use | Named, if the map marker can show it (a small probe with P-S10). A story reads better in a place with a name |
| S19 | Massacres of civilians (4.6 rule W3) | Quota 0%, 5%, 10% of civilian sites; the cause list | 5%, with the cause list as written |
| S20 | Evacuated civilians returning as the same people (4.14 rule 7) | Yes, once a site; no, only relatives and neighbours return | Yes, once. It follows from "evacuated, not slaughtered", and homecoming is among the strongest civilian stories |
| S21 | Who knew the dead (4.14 rule 5) | The weight table | As written: relatives 3% among soldiers and outlaws, 38% among civilians |
| S22 | How much to read (4.7 rule R9, 4.15) | Word budgets and story depth by site size | As written: less text than vanilla, more story |

### 7.4 Self-checks run on this document

- The originality gate (5.4) was run on this file section by section, and on `samples.md` (`k_runs.py`). Results are in appendix B.
- Every record named in backticks was checked against the editor ids of the five games (`x_refcheck.py`): 151 names, all found.
- Counts in sections 1 to 3 and 6 were re-run from the scripts of appendix A on 2026-12-22.

### 7.5 Risks

| Risk | Meets it |
|---|---|
| The library reads as one author | Gold set by hand; style bands per faction; judges mark "sameness" across a batch; schemas force different forms (list, log, letter, form, wall) |
| A story contradicts the game state after some sequence of events nobody tested | The model is the single source; the scenario matrix walks every transition; G-S1 over 10,000 seeds; in the game a failed check falls back and logs |
| E2 fails a probe | E1 fallback is designed in; the library format does not change |
| Bodies and events misbehave in the engine | Each is behind its own probe; tier T0 needs none of them except P-S8 |
| The reading load is too high for players who do not read | R9 budgets; every story also reads from props alone at a lower level (hook, payoff); nothing gates progress |
| Model-drafted text in a public mod draws criticism | Say so in the readme; the gates and the human sample are the answer to quality; originality is measured, not assumed |
| The thin factions sound wrong | S17: marth corrects; keep their share of generated text low until corrected |
| Save growth | 8 to 10 bytes a site in the save; chapters in the append-only side file |

### 7.6 What this design asks of the other plans

| Asked of | What |
|---|---|
| Layout plan 3.2, modules | The slot roles of 4.8, at least two per room module (decision S16) |
| Layout plan 5.5, takeover table | One refinement: bodies and traces that belong to a story chapter and lie in a sealed, secret, collapsed or hazardous place are kept; everything else is cleared as the table says. One new stored fact per takeover: what was done with the dead |
| Layout plan 5.5, clean-up without a takeover | After the player's assault or a damage event the holder clears its own dead by the same rule as a takeover: the player away, and 24 game hours passed |
| Layout plan 5.3, side file | A second append-only side file `stories.lsl`, or a second record type in `layouts.lsl` |
| Layout plan 5.5, `SITS` | 8 to 10 bytes a site of story state beside it |
| Layout plan 7.4, pooled objects | Story terminals: pooled with per-reference entries, or created per site (probe P-S5) |
| Layout plan 4.1, the named guard who carries a key | The name comes from the story's cast |
| Layout plan, damageable sections | A room cut off by damage counts as a sealed place while the damage lasts |
| War layer | For each change of holder or condition: the outcome (forced, evacuated, withdrew, abandoned, deal), the attacker, the day. Zone status now and at founding; the authority and its response time |
| Faction table | New columns: kind (militant authority, militant outlaw, corporate, civilian), stance weights, corpse limit, what it does with the dead, `knew_weights`, carrier mix, style-guide row, story-kind weights |

---

## 8. Revision: stories emerge from the site's history (marth's rulings, 2026-12-22)

This section is newer than sections 0 to 7 and wins wherever they disagree. It was written under a budget stop, so it is short, and sections 4 and 5 above were not rewritten to match.

### 8.1 The rulings, and what they replace

- **No pre-written stories.** marth: "Pre-written stories violate a living world principle. In essence we want to take Todd's bad ideas, and force them into the shape people wanted without violating either side." A story must come out of what happened at that site in the simulation: its holders, takeovers, damage and repair, raids and responses, and the player's own acts. Offline writing may supply building blocks (voice, sentence-level variants keyed to event facts, registers, names), never plots or casts.
- **The first story.** marth: "likely both": planet, location type and layout determine the story, and props and details tell it; sometimes the story dictates the design.

| Replaced | By |
|---|---|
| 4.3: schemas (authored story graphs) and their instances | The site's event log (8.2) |
| 4.6: story kinds as things the algorithm chooses | The same list as patterns the planner recognises in a log. The weights by holder kind become weights of the life rules |
| 4.12: the use-once ledger of sets | Repetition rules on sentences (8.5); story distance is still measured, on the planned story |
| 5.2 to 5.8: authored sets with variation points; library size; the library entry | 8.5 |
| Decisions S2, S3, S4, S5 | 8.7 |

Kept as written: sections 1 to 3 (with the corrections of 8.8), time layers (4.4), stances and the corpse rule (4.5), the world rules (4.6), placement, props, live tiers and checks (4.7 to 4.11), determinism, chapters and budgets (4.13 to 4.15), the engine facts (6).

### 8.2 The method

1. **Event log.** Every site has a log of typed events with a day, the people involved, a place, who knows of it, and the earlier events that caused it. Three sources: the **world** (what is given when the site is first generated), the **war layer** (holders, attacks, raids, responders, protection, supply, condition), and the site's **life rules**. The player's acts are a fourth source during play.
2. **Life rules.** Between war events a small rule set runs on the site's people (a role, a want, two traits, ties to each other) and on a few pressures that the world state sets (supply, danger, environment, wear, boredom, secrets). A rule has a condition and an integer dice roll, and produces an event with its causes. Examples from the two worked stories: a bored garrison adopts something; refused a part, a keeper overruns the machine once; when a post falls, whoever holds its asset denies it to the enemy; an inherited living thing is kept if one newcomer has the trait for it; a secret two people share and never speak of is written down by each. Rules are data, per kind of holder.
3. **Planner.** It reads the log and applies three rule families. *Document rules*: who would have written this event down, in what form, and where would it lie (a commander logs on the post terminal; a secret is written only by its holder, to the closest person who left, and hidden). *Trace rules*: what the event leaves in a room. *Craft rules*, which are the findings of 2.9 turned into requirements on the plan: four or more kinds of beat among the told events; a thing, number or phrase shared by two events returns in a later text; one writer believes what the log shows to be false; one told event has its end shown only by a room; a writer's state changes with what happened to them and picks the variant; no text answers a question before the walk has raised it (4.7). A log that cannot meet them gets fewer texts, not padding: a quiet site gets an anecdote.
4. **Realiser.** A document is a frame and one **move** for each event it tells. A move is one to three sentences (or one exchange of a recording) for one event type, in one voice, with conditions on the event's facts and slots for names, numbers and things. Moves join only at sentence boundaries. Which moves are used, in what order and with what content is decided by the log.
5. **Checks** as in 4.11, plus 8.4 and 8.6.

"Never a plot" as a testable rule: the bank holds no sequence of events and no person. A move may state only what its conditions and slots give it.

### 8.3 What the simulation must record

| Record | Fields | Size |
|---|---|---|
| Event | Type (1 byte); source and who knows (1); game day, negative before the campaign (4); actor and target as cast indices (2); room (1); two cause links (2); two values: a count, an outcome, a thing (4); flags (1) | 16 bytes |
| Person | Name seed (4); role, want, two traits, fate (5); two ties: person and kind (3) | 12 bytes |
| Snapshot at first generation | Holder, builder, condition, zone status, protector, planet facts, layout features used as anchors | about 32 bytes |

- A site has 20 to 30 events when first generated (the two worked examples: 28 and 21) and 8 to 16 people: about 0.5 to 0.7 KB in the campaign side file, then 16 bytes for each later event. 2,000 sites: about 1.5 MB. Per save, as in 4.14: a pointer to the head of the log and the play facts, 11 to 15 bytes a site. These are sums of the field sizes above, not measurements.
- Life events are stored once rolled. A later version of the rules never rewrites a site's past.
- **Asked of the war layer, per site:** founding (builder, day, zone status then); zone status changes; protection begins and ends; evacuation; every attack and raid with attacker, outcome, losses on each side as counts, responder and response time; holder change and what the new holder wants the site for; supply state (relief or resupply overdue); condition and damage changes with their cause; repair steps.
- **Asked of play state:** kills of named people, the boss kill, a captive freed, seals, secrets and gates opened, story items taken.

### 8.4 The first chapter, and when the story may shape the layout

**Synthesis.** At first generation the site has a present and no past. The past is built in three steps:
1. *Anchors.* The events the present requires: a founding by the builder; if the holder is not the builder, an end of the builder's era with an outcome the world rules allow for that pair in that zone (4.14); if the site is damaged, a cause the planet or the war layer can supply; if it is protected, the day protection began. Every layout feature that needs a reason is an anchor too: a secret (someone made or used it), a sealed dead end, a damaged section, a load edge's reason, the vault.
2. *Fill.* The life rules run forward from the founding to today between the anchors. The anchors are fixed; the fill supplies their causes (why the venture failed, why the post fell).
3. *Freeze.* The result is stored with the snapshot. From then on the log only grows, from real events.

It stays consistent with the living world because synthesized history is local: it states nothing about other sites, named leaders or battles the war layer does not hold; people who left are "elsewhere"; the zone status at founding is the status at campaign start unless the war layer knows better; and the world rules bind synthesized events exactly as real ones.

**Layout leads; the story may ask.** By default the story is fitted to the layout, whose features become anchors. The anchor step runs before the layout step and may hand it at most one request (two for the largest sites), from a fixed list that is already the layout generator's own vocabulary: a dead-end room near the boss room; a secret; a damageable section; a second part behind a load edge with a given reason; a dead-end branch of two or more rooms that can be barricaded. A request is a preference among candidates that already pass V1 to V9 and the J rules. It never relaxes a rule, and a requested feature counts in the 50% distance like any other. If no candidate has it within the candidate budget, the request is dropped and the anchor is rolled again without it. First value: 15% of sites carry a request (decision S26); none in Lite, where layouts are pre-certified.

**Order of one pass.** Seed, snapshot of the world state, holder history and anchors, request, layout (the layout plan's generator and checks, unchanged), layout features back as anchors, life fill, planner, binding to slots, checks, dressing. Each step draws from its own stream `H(site identity, campaign id, step, counter)`; integers only; the same inputs give the same site on every platform.

| Id | Check for the coupling |
|---|---|
| CP1 | Every secret, sealed room, damaged section, load-edge reason and vault has an event that explains it |
| CP2 | Every anchor that needs a place got a room of the right kind, or was dropped together with everything it caused |
| CP3 | A layout made under a request passes V1 to V9 and the J rules with the request ignored |
| CP4 | On the tuning harness: the share of sites with a request stays in its band per planet, and V9 fails no more often with requests than without |
| CP5 | Every synthesized event satisfies the world rules against the stored snapshot |
| CP6 | A stored log is never synthesized again. A lost one is rebuilt from the site record, and that is logged |

### 8.5 Text: the options under the ruling

| Rank | Option | Quality | Effort and size | Risk |
|---|---|---|---|---|
| 1 | **Planner with a bank of moves**, written offline, gated; craft rules and quality gates (8.6) | Set by the bank and the rules; unknown until the prototype prints sites | About 150 event types and 12 voices; not every event in every voice: 2,500 to 4,000 moves of 25 words, about 0.5 MB a language (an estimate, not a count) | The same sentence met twice. Rule: a variant once per site, and for the turn and the deep reading not within the 200 most recent sites; three or more variants for every frequent event |
| 2 | **1 with hand-finished moves** for the fifty most frequent events and for every turn | Highest reachable | A writer's weeks on top of 1 | None added |
| 3 | Document templates with conditional sentences (was D) | Right for institutional forms | Part of 1 | Thin voice if used elsewhere |
| 4 | Fragments inside a sentence (was A) | Lowest; vanilla's joins were marked 2 of 5 | Small | Signs, labels and lists only |
| 5 | A model on the player's machine writing from the plan (was E, F) | Unknown each time | Gigabytes | Unchecked text, not deterministic. Not for the mod |
| Out | Authored sets (was B, C, G as sets) | | | Ruled out by marth |

What is lost with authored sets is sentences written for each other across a whole story. It is recovered by computing the links instead of writing them: returning things, a private joke that belongs to a tie between two people, a belief set against a fact.

**Engine consequence.** Text is now assembled for each placed slate and terminal, so route E3 of 6.4 (our own text store and one hook on the replacement function) becomes the main route. E2 can carry assembled text only if a token may stand for a whole sentence and may contain further tokens (new probe P-S14). E1 serves fixed functional texts only. Terminals have a vanilla path in the dynamic body-text items of 6.2.

**Translation.** One bank per language. Moves carry conditions for grammatical gender and number; names are not inflected. English first.

**Lite.** Layout seeds stay pre-certified. Stories are generated during play even in Lite, because they depend on the campaign. What is certified offline is the bank and the rules, by simulation.

### 8.6 How quality reaches the level of vanilla's best without authored sets

- **The level.** Vanilla's linked outpost sets: 3.75. Starfield's ship and station stories: 3.9 (53 stories). Its hand-made ship encounters: 4.6 (19 stories), against 3.4 for the other 270 Starfield stories (CODED).
- **What the best have is structure.** The ship encounters have four or more beats in 100% of cases (others 38%), a returning detail in 84% (39%), a room that finishes the text in 89% (17%). Across all games, stories of 120 to 500 words with four beats and a callback are marked 4.0 to 4.25 (8.8). A planner can require every one of these of a log before telling it.
- **What structure cannot give is the sentence.** Vanilla's pools of interchangeable texts are marked 3.0. So: whole sentences only, one event per move, variants keyed to the writer's state, and gates measured on generated sites rather than on the bank.

| Gate | Pass mark |
|---|---|
| G-E1 Coverage | Over 100,000 simulated sites, every event and voice that occurs has three or more variants; gaps are listed |
| G-E2 Craft | 90% of sites planned as a full story meet four of the six craft rules; the rest are cut down to an anecdote |
| G-E3 Blind marks | Readers using the corpus rubric mark 100 generated sites mixed with vanilla Starfield sites: mean 3.8 or more, 60% at 4 or more, no contradiction between text, props and the living |
| G-E4 Originality | The gate of 5.4 on 10,000 assembled documents, not only on the moves |
| G-E5 Repetition | No sentence twice in a site; the scope rule of 8.5 holds |

**Status, stated plainly.** No generator output exists. The two examples in `_local/story-examples/A/` (a UC listening post lost and retaken; a homestead under Ranger protection) were worked by hand under these rules: an event log first, then texts tied to its events. They show what the method aims at. They are not evidence of what a bank produces on average; gate G-E3 is.

### 8.7 Decisions changed and added

| # | Decision | Options | Recommendation |
|---|---|---|---|
| S2 | Where the text comes from | 8.5 | Options 1 and 2 together; templates for forms; fragments for labels |
| S3 | How text reaches the game | E3 hook; E2 if probe P-S14 passes; E1 | E3 as the main route (tier A work); E1 for fixed functional texts |
| S4 | Size of the bank | 600 moves (one site type, three kinds of holder); 2,500 to 4,000 | 600 for the prototype; release size set by gate G-E1, not by a target |
| S5 | What marth reviews | Bank entries; generated sites | Twenty generated sites for each bank release, with their event logs |
| S23 | Story seals and story keys | Seals as a lock of the lowest level on a dead-end door; one generic story key; none | Lowest-level lock first. A seal is never a closed edge of the layout, so V3, V4 and V8 hold unchanged |
| S24 | How to read concept rule C9 | One story per six rooms; one room in six holds an element of a story | The second; the layout plan's "1 to 3 sets" becomes the budget table of 4.15 |
| S25 | Frontier claims | May civilians found a site where no authority answers? Never; rarely | Rarely (5% of civilian sites at most), recorded at founding. These are the only civilian sites an outlaw can take, and their people are driven off alive |
| S26 | How often the story may ask the layout for a feature | 0%; 15%; 30% | 15%, and 0% in Lite |
| S27 | How much life is simulated | (a) Events for a period are rolled when the site is next brought up to date, from the war layer's real events for that period; (b) daily for sites near the player; (c) daily for all sites | (a). It is what happened, decided once and stored, at no cost while the player is elsewhere |

Under S11 (tone limits), add: a child appears in texts and traces only and is never placed as an actor, since any site can turn violent.

### 8.8 Corrections to sections 0 to 7

An Opus review of the document as it stood before this section raised 49 points. These change a number or a conclusion; each was recomputed from the hand-coding (`m_reveal.py`, `m_len.py`, `m_dist.py`). The text above still carries the old wording.

- **Section 0 item 1, and 2.5.** "The reveal is the deepest text in 71%" counted ties. Of 263 stories whose texts lie at several known depths, the reveal is the deepest text in 46% (35% by chance) and the last written in 40% (22% by chance). The corpus shows no law of placement. Placing the turn late is this design's choice.
- **2.9 and rule R9.** Marks rise with length throughout (1,000 words and more: 4.38, 68 stories). With four beats and a callback, 250 to 500 words (4.25) does as well as 500 to 1,000 (4.23).
- **Section 0 items 4 and 8, and 6.3.** The vanilla baseline compares linked sets (3.75; 12 stories) with pools of interchangeable single texts (3.0; 38 units), by one reader. It does not test fragments against authored text. The pool that uses the fragments is the best of the pools (3.5).
- **2.3.** "The writer goes under" is the main kind of 1 of 289 Starfield stories, not of none.
- **Section 0 item 3.** Bodies staged with props: 18%, or 25% without the generic encounter bodies. "22% of sites without a story" is 22% of packs and 21% of sites (30 of 144).
- **1.2.** Fallout 3, New Vegas and Skyrim had one reader each. Differences of less than about 0.2 marks between games are within the spread between readers.
- **5.4 and Appendix B.** Fallout 3 and New Vegas were calibrated against three other games, the rest against four.
- **5.5.** The arithmetic on library size falls with the library.
- **Labels.** This document's R, L, D, T and W families collide with those of `PLAN-PROCGEN.md`. Rename on merge: SR, LR, "depth", "tier", WR.

Design points from the same review that are settled in outline but not written into section 4: the corpse rule tested against the state applied to each part of a site, with a stored use state for every room; the full rules applied only to the present holder's era, with lighter checks for older eras; civilians who lose a site by force are driven off or evacuated alive (the "losers are dead" rule is for militant holders); chapters rolled when a part is brought up to date, not when decided; fading by era, not by chapter; a "protector" field in the site record; every roster row of `DESIGN.md` mapped to a holder kind.

### 8.9 Prototype status

`storyx0.py`, `bank0.py` and `sheet0.py` in `_local/research-tools/story/` are an unfinished first draft of the generator for one site type (life rules, planner, realiser). Work stopped for budget before it ran to completion, and the files are out of step with each other. `samples.md` predates the ruling: it is a written set and was not regenerated. The first step when work resumes: finish the prototype for one site type with three kinds of holder and a bank of about 600 moves, and print twenty sites with their event logs for marth.

---

## Appendix A. Scripts

All in `_local/research-tools/story/` (git-ignored). Extracted game text stays under `corpus/` there and is never committed.

| Script | Does |
|---|---|
| `esmlib.py`, `arc.py`, `peek.py`, `census.py` | Readers for plugins, string tables and both archive formats; record census |
| `a_base.py`, `c_refs.py`, `d_sites.py`, `site.py`, `corp.py` | Extract base forms and texts; placed references; sites and depth; the corpus loader |
| `e_stats.py`, `j_quant.py` | Counts per game; placement statistics of 2.1 |
| `g_props.py`, `g_sfprops.py`, `g_tableau.py`, `g_tab2.py`, `g_graffiti.py` | Prop categories; Starfield prop search; body tableaux; wall words rebuilt from letter decals |
| `h_locstory.py`, `i_live.py`, `pex.py` | `LocStory*` forms; quests, scenes and line types; script string tables |
| `f_packs.py`, `f_assign.py`, `f_procpacks.py` | Reading packs for the hand-coding; packs for vanilla's run-time story material |
| `m_agg.py`, `m_ex.py` | Aggregate of the hand-coding (tables of section 2); examples by record id |
| `v_stats.py`, `v_lex.py`, `v_lore.py`, `v_kwic.py`, `v_read.py` | Starfield voice counts, per-faction statistics, year mentions, keyword in context, reading samples |
| `k_gate.py`, `k_runs.py`, `k_names.py` | Originality gate (build, calibrate, score a file); list of shared word runs in a file; name check against all five games |
| `x_refcheck.py` | Checks the record names cited in this document against the games' editor ids |
| `samples.md` | The six writing samples for marth's blind comparison |

Hand-coding data: `corpus/handcode/*.jsonl` (937 stories), `corpus/handcode_proc/proc_1.jsonl` (vanilla's run-time material), rubric `corpus/packs/RUBRIC.md`.


## Appendix B. Originality gate results (2026-12-22)

Share of 5-word runs also found in the five games' texts and dialogue, and the longest shared run, by `k_runs.py`. Thresholds: share at most 8%, no run of 8 words or more.

| Text | Words | 5-word runs shared | Longest shared run |
|---|---|---|---|
| `samples.md` sample 1 (slate) | 120 | 0 | 0 |
| sample 2 (terminal entry) | 126 | 0 | 0 |
| sample 3 (terminal entry) | 139 | 0 | 0 |
| sample 4 (slate) | 146 | 0.7% (one everyday run) | 5 |
| sample 5 (audio log transcript) | 171 | 0 | 0 |
| sample 6 (rooms and props) | 620 | 0.3% (two everyday runs) | 5 |
| This document, sections 0 to 7 and appendix A | 25,000 | 0 to 0.24% by section | 6 (one run of six common words in section 6) |

For comparison, unrelated texts of the five games share 2 to 3% of their 5-word runs with each other (5.4).

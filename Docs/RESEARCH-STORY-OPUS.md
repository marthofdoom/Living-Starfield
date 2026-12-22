# Stories for generated sites: research and design

Research for the story layer of the site generator (PLAN-PROCGEN 3.2, 4.6, 4.8, 5.5), written by an Opus 5.6 agent as an independent parallel run, 22 December 2026. The other run's files were not read. Nothing here is built into the mod yet. No text from a Bethesda game is quoted beyond single words and record names.

**Marks:** READ = read in the game's program. DATA = measured in plugin files and archives. CODED = judged by AI readers with a fixed codebook. WEB = from a web source (section 13). TEST = tried in my offline model. INFERRED = my conclusion.

## R. Revision: stories emerge from what happened at the site

**marth's rulings, 22 December 2026.** "Pre-written stories violate a living world principle." So there is no library of finished stories, plots or casts. And on a site's first story, marth's view is "likely both": the place shapes the story, and sometimes the story shapes the place. **Where this section and the older text differ, this section counts.**

**Still valid:** the analysis (1, 2), voice and lore (3), people, chapters and peace rule (5, 6), checks (7), originality gate (8.3), engine facts (9.1, 9.3). My tests of placing, saving and chapters also stand: 36,904 of 36,904 planted faults found, and nothing moved in 9,272 visits. A separate raid test missed 1 of 9,707 planted faults (a raid on civilians without help). I have not looked into that one. **Replaced:** story packs and choosing them (4.3, 4.4), the ranking and the writers' room for whole stories (8.1, 8.2, 8.4), text route A for stories (9.2), the prototype (10.1), and decisions S1, S2, S4, S11, S12, S13.

### R1. How a story comes about

1. **Outside facts.** The war layer gives holders, raids, damage, repair, supply and evacuation. The planet gives ore, air, weather. The player's own acts count too.
2. **Life at the site.** Four to eight named people with a temper, a wish, a habit and an object live in the site's real rooms. They have stocks, machines that wear, and one number that somebody above them watches. Rules let them warn, ignore, steal, lie, blame the wrong person, share, confess. **Every event stores its cause and who knows of it.** Results are real: rifles that a captain sold are missing in the fight.
3. **Finder.** Searches the events for patterns worth telling, such as a hidden act with consequences, a wrong suspect, a promise built on an error.
4. **Text planner.** Picks three to six people who would write something down. Each knows only what that person knew on that day.
5. **Beat bank.** Written offline: units of one to four sentences, each for *one* kind of event seen from *one* side ("I took it", "I was blamed for it", "I heard about it"), by role, temper and faction, with gaps for the real names, numbers and rooms. No unit knows a plot. The most exact unused unit wins.
6. **Checks** on facts, knowledge, dates, names, repetition, lore. Units pass the originality gate and a review before they ship.

### R2. How this can reach the level of the derelict ships

| What makes them good (2.6, 2.7) | Rule in the generator |
|---|---|
| Cause and outcome can both be found | every event has a stored cause; the planner must cover both ends |
| Several people tell the same event | at least two pieces of evidence for each key event, by different writers |
| The reader knows more than the writer | knowledge is stored per person, so errors arise by themselves |
| A late turn | the text with the secret lies deeper than the text with the false belief |
| Petty detail, named objects | habits and objects belong to the person and appear in texts *and* as props |
| Not too tidy | at most every third text ends on a point; one loose end stays |

A site's unseen past can also be tried several times with the same outside facts. The finder keeps the best version. After the first visit it is fixed.

**What is shown and what is not.** Only the life simulation exists, for one mine with a company and then a Fleet crew: 1,500 runs, 21 to 99 events each, 61 on average, 51 kinds, every event with a time and, where it has one, a cause that came before it (TEST). A first bank of 323 units is drafted and unreviewed. Finder, planner, text assembly and civilian rules are not built. **So it is not yet shown that assembled texts read as well as hand-written ones. That is the main risk, and the prototype must answer it first.** The runs also showed a gap: letters and people sometimes moved without a ship. That needs a rule.

Two examples: `_local/story-examples/B/`. In story 1 the history is a real run, in story 2 it was played by hand, and the wording is by hand in both. The older `samples.md` ("Nine Percent") has a fixed plot and no longer shows the method.

### R3. The first story of a site

**Where its past comes from.** At first generation the world knows only the outside: planet, type, holder and since when, peace or contest, condition. The generator works **backwards** from that to an outline of earlier chapters that must end exactly in today's state. "Being repaired" needs a storm or a raid. Civilians need peace through their whole chapter. The outline uses the same event format as later history, marked "seeded". From then on the war layer only adds to it and never rewrites it.

**When the story may shape the layout.** The layout leads. Events happen in the rooms that exist. Only an event that leaves a mark on the building may ask for something:

| Event in the outline | May ask for | If refused |
|---|---|---|
| sickness, murder, something locked away | a side room that can be shut | a grave outside, a shut locker |
| forced entry | a breach as a second way in | a forced main door |
| accident, quake, bomb | a collapsed section | one blocked room |
| dug too deep, hid too much | a lift annex | a sealed shaft without rooms |
| last stand | a barricaded wing | one barricaded room |
| hiding, smuggling | the hidden room next to a certain room | the hidden room where it is |

- At most one firm request and one wish per site, in about **a quarter of sites** (my proposal, not measured). Damage that the site's *condition* demands does not count.
- A request only narrows the choice of pieces. V1 to V9, the Jaquays rules and the 50% rule apply unchanged. After eight failed tries the request is dropped, and the *event* is replaced, never the rule.
- **Correction:** I had reported that only 41% of outposts with fixed rooms got a story. That compared two different models. Like for like it was 78% with fixed rooms and 99% with open ones. With emergent stories the gap should matter less, because events use the rooms that are there.

**Order in one pass:** seed, planet, type, holder, zone, condition → outline of the past → requests → layout and its checks (up to eight tries) → room purposes fixed → life simulated in these rooms → finder → text planner → bodies, props, key hints, texts → checks → stored at the first visit.

**Determinism:** a separate random stream for each step and chapter, whole numbers only, fixed order of lists. The number of tries and the rules version are stored. A visited site is never generated again. **Lite:** certified layouts carry a tag for what they offer, and a request picks a layout with that tag.

**Checks for the coupling**

| | |
|---|---|
| CG1 | The outline ends in today's holder, date, previous holder, zone and condition |
| CG2 | Every granted feature has one event as its reason, and every such event leaves a trace |
| CG3 | A refused request appears in no event and no text |
| CG4 | Sites with requests pass the same layout checks; their share stays in its limits over 10,000 seeds |
| CG5 | Events happen only in rooms that exist and had that purpose on that day; a shut room is never on the main line |
| CG6 | Same input, same bytes on every platform, including the number of tries |
| CG7 | Later chapters never change the seeded past |

### R4. What must be stored (estimates, to be measured)

| | Content | Size |
|---|---|---|
| Outside fact | kind, holder, cause, time, amount | 12 bytes each, for every site |
| Event | time, kind, who, whom, thing, amount, room, cause, who knows, result | 16 bytes, up to 24 kept |
| Person | names, role, temper, wish, habit, object, fate | 12 bytes, up to 8 |
| Text | writer, day, place, numbers of the units used | about 25 bytes, up to 6 |
| Prop | what, where, state | 6 bytes, about 11 |

About **0.7 KB for a visited site**, and only the outside facts for all others. 300 visited sites would need about 0.2 MB. The plan's budget is 0.3 MB for everything (plan 7.6), so it probably has to grow.

### R5. Where the sentences come from: options under the ruling

| # | Option | Quality | Effort (my estimate) | Risks |
|---|---|---|---|---|
| **1** | **Event-driven planner, beat bank and checks** | could be high; unproven | 10,000 to 15,000 units for the first public version, about 4 million output tokens (8 hours) | seams between units; repetition while the bank is small |
| 2 | Option 1 plus a separate program with a large language model that writes from the same facts, passes the same checks, and stores the text in the save | probably the best prose | large | cost, privacy, needs a connection; only as an optional extra, not for Lite |
| 3 | Option 1 plus a small model on the player's computer that smooths the seams | uneven | large | wrong facts, hardware |
| 4 | Sentence grammar only | low to medium | small | flat, repeats quickly |
| 5 | No prose: props, letters, lists, boards | true but thin | small | part of option 1 anyway |

**Recommendation: 1,** with 5 inside it from the first day and 2 left open for later.

**Consequence for the engine:** each text now exists only in one save, so one record per text no longer works. We need a pool of empty `BOOK` and terminal records and route C (9.2), where our DLL supplies the text when the menu asks. The places in the program are known, but nothing of it is built or tested. It is tier A: planned by Fable, coded and reviewed by Opus.

**Translation:** each language needs its own bank, not just a string file.

### R6. Decisions for marth

| | Question | My recommendation |
|---|---|---|
| **S1** | Text route | option 1 |
| **S2** | How much story per place? | let the finder decide: a full story only when the events are good enough, otherwise one text or traces |
| **S4** | May the story ask the layout for something? | yes, as in R3, in about a quarter of sites |
| **S11** | How large does the bank grow? | about 1,000 units for the prototype. More only after the blind test in S13 |
| **S12** | Engine hook with a pool of empty records? | yes. Without it there are no unique texts |
| **S13** | When do we go on or stop? | blind test of assembled texts against vanilla. Go on only if they reach the level of the derelict ships |
| **S15** | May life at the site change the game (sold rifles missing, broken lift)? | yes, small effects; never holders, raids or the war |
| **S16** | Larger save budget? | yes, after measuring |

S3, S5 to S10 and S14 stay as they are in section 11.

**First prototype:** finder, planner and assembly for the mine, the civilian rules, about 1,000 units, ten review sheets, the blind test. About 150,000 output tokens (18 minutes of writing), without review rounds.

## 0. Summary

### What I found

1. **There is a common pattern, and it can be computed.** Under almost every story in six games lies the same shape: a hope, ordinary friction, a sign misread, a choice, a turn, different people answering differently, and remains that later people misunderstand. The player enters at the end and climbs back up (2.1).
2. **Starfield already has a recipe for great small stories, on its derelict ships.** A few named people, 3 to 6 texts with 800 words, each body with its own slate, everybody writing about the others. They score 3.8 of 5; small dungeons with the same props score 2.8 (2.7). That recipe fits into a 12-room outpost.
3. **Vanilla's biggest gap is what marth asked about.** In 93% of the places where new occupants live on top of an older story, nothing shows that they noticed (2.8). A site whose people react to its past would do something that vanilla almost never does.
4. **A site can carry a history.** One list of events produces both the objects and the texts, so they cannot contradict each other. Takeovers, damage, repair and evacuation add chapters, older ones fade. In my model 10,000 sites with up to eight chapters broke no rule, and all 36,904 planted faults of the final test were found (4.10, R).
5. **The place leads, the story may ask.** Events happen in the rooms that exist. About a quarter of sites may ask the layout for one feature (R3).
6. **No finished stories.** After marth's ruling every story comes out of the site's own history. Only small building blocks are written offline (R1, R5).
7. **The game can already write on walls.** Complete sets of letters for signs, spray paint and whiteboards are ordinary objects, so a site can show true, current words without any text record (4.6).
8. **My own samples show both the promise and the problem.** In a blind test five AI judges gave my texts about 8 of 10 and random Starfield texts of the same size a little over 4. But in the first round they recognised every one of mine as machine-made: too tidy. After a revision they were much less sure. The writing process now has rules against this, and marth's ear remains the final judge (10.4).

### What I recommend, and what marth needs to decide

See section R. It replaces the library of 40 and 300 stories that an earlier version of this report recommended.

### Contents

R Revision. 1 Corpus. 2 How Bethesda's places tell stories. 3 Voice and lore. 4 The algorithm. 5 The story and the people who live there now. 6 A story that goes on. 7 Verification rules. 8 Where the sentences come from. 9 Engine facts. 10 Prototype plan. 11 Decisions. 12 Risks. 13 Sources. The writing samples are in `_local/research-tools/story-opus/samples.md`.

## 1. The corpus

### 1.1 What was extracted

All readable text and all spoken lines of six games were read from the plugins and string tables that marth owns, into private databases in `_local/research-tools/story-opus/corpus/`. Nothing from it is in this report except record ids and a few single words.

| Game | Books, slates, notes | Audio logs | Terminal pages | Unique readable words | Sites with text of their own | Sites read and coded |
|---|---|---|---|---|---|---|
| Oblivion (from the Remaster's `Oblivion.esm`) | 931 | none | none | 327,000 | 484 | 48 |
| Fallout 3 + five add-ons | 936 | 126 | 1,972 | 139,000 | 286 | 50 |
| Fallout: New Vegas + five add-ons | 1,183 | 24 | 1,776 | 145,000 | 203 | 50 |
| Skyrim + add-ons | 1,004 | none | none | 420,000 | 557 | 65 |
| Fallout 4 + add-ons | 361 | 207 | 3,625 | 216,000 | 339 | 84 |
| Starfield + Shattered Space, Trackers Alliance, Terran Armada, Free Lanes | 1,159 | 179 | 2,107 | 237,000 | 347 | 213 |
| **All** | **5,574** | **536** | **9,480** | **1.48 million** | **2,216** | **510** |

With dialogue and messages the text used for the originality check is 6.63 million words.

### 1.2 Method

1. **Text by place.** Every slate, note, terminal and audio log was linked to the place where it stands or whose residents carry it, with the bodies, blood, living people and props around it. 1,048 places have enough of their own text to be read as a story ("dossiers").
2. **Walking order.** For interiors the navigation mesh was read, the walk from the entrance to the goal computed, and every text given a depth: 0 is the entrance, 1 is the goal, above 1 is beyond the goal. (My reader for Starfield's navigation mesh is a by-product that plan task R5 can use.)
3. **Reading, not keyword counting.** 510 places were read completely and coded with a fixed codebook (what happened, to whom, why, how it ends, how the reader learns it, which craft devices are used, and for each text its form, voice, tone, reliability and beats): every Starfield dossier and a random third of the older games. Sonnet agents coded; Opus coded 40 places a second time to measure agreement (1.4).
4. **Form measurements** on all texts: lengths, sentence length, contractions, swearing, signatures, dates.
5. **My own reading**, to check what the coding says: 19 Starfield places in full, the examples named in 2.6, and text samples from every faction. For the two longest examples (Vault 87, Legacy) I read parts and rely on the coders for the rest.

### 1.3 Gaps

- Morrowind and Fallout 76 are not installed. Oblivion's text comes from the Remaster.
- Poses and staging were not seen, only counted: plugin data says that a body lies next to a slate, a bottle and blood, not how it looks. A visual pass over screenshots of 20 good vanilla scenes would add this (cheap, needs the game, so left for later).
- Quality scores are AI readers' judgements. Use them to compare groups, not as absolute marks.
- In 50 of Starfield's 186 voiced audio logs, and 14 of Fallout 4's 209, some lines stood in the wrong order when the readers coded them. A jury noticed it late; the corpus is corrected now. It touched 10 coded Starfield places, whose scores are no lower than the others, so I did not repeat the coding.

### 1.4 How far to trust the coding

Two independent readers (Sonnet and Opus) coded the same 40 places. They chose the same main kind of story for 93% (kappa 0.92), the same amount of story for 93% (0.89) and the same cause for 82% (0.80). How a story ends (0.66) and how it is revealed (0.71) are softer categories. Quality scores were identical for 80% and never more than one point apart. The single story steps in a text agree least (overlap 57%), so use step counts as rough sizes.

## 2. How Bethesda's places tell stories

Shares come from the coded places (CODED: 213 in Starfield, 297 in the older games); positions, distances and lengths are measured on the plugin data (DATA). With these sample sizes a share near 50% is uncertain by about 7 points for Starfield and 6 for the older games.

### 2.1 The pattern

Under almost every story in all six games lies the same shape:

> A place is built for a purpose, and somebody hopes for something there. Ordinary friction: work, food, rivals. A sign that nobody reads correctly. A choice, or a secret. It turns. Each person answers in their own way. Something is left behind, and later people find it, use it or misunderstand it. **The player comes in at the end and climbs back up.**

This can be made into an algorithm, because every step leaves two kinds of evidence, something written and something lying there. Section 4 does that.

### 2.2 Which stories are told

| Main kind of the place | Starfield | Older games | In plain words |
|---|---|---|---|
| Everyday life | 16% | 12% | work gripes, pranks, plans; no disaster |
| A group at its present business | 13% | 16% | a gang, army or company with a plan or a feud |
| Experiment | 8% | 8% | research goes wrong or is cruel |
| Attack | 8% | 4% | raiders come to a working place |
| Love, family, friendship | 8% | 8% | lost or kept |
| Stranded | 7% | 2% | air, power or food runs out |
| Heist | 6% | 4% | a crime and its fallout |
| Something gets in or out | 6% | 4% | creatures, dug up or released |
| Greed | 4% | 1% | warnings ignored for the schedule |
| Betrayal, mutiny, machine, sickness, secret, hunt, accident, cult, putting things right | 2 to 3% each | 1 to 6% each | |
| Doom from outside (bombs, war) | 1% | 4% | |
| A last stand | under 1% | under 1% | rarer than one remembers |

- **Causes in Starfield:** greed 22%, none at all 14%, negligence 9%, attack 8%, curiosity 7%, shortage, faith and creatures 5% each. In the older games war stands next to greed (16 and 18%).
- **Endings in Starfield:** still going on 24%, everybody dead 23%, some dead 21%, never told 18%. Only 1% end in a rescue.
- **Missing kinds.** My readers kept meeting stories for which the list had no name. They are good material for us: desertion, captivity and forced service, inheritance, a business closing down, failed diplomacy, a settlement slowly giving up, a machine waking up.

### 2.3 How much story a place has

| | Starfield | Older games |
|---|---|---|
| Rich story: several stages, or several people adding to each other | 45% | 21% |
| Story with cause and outcome | 15% | 15% |
| Vignette: one moment, one plan | 30% | 39% |
| Texts, but no story | 11% | 24% |
| Different story steps in a vignette, a story, a rich story (medians) | 3, 5, 8 | 3, 4, 8 |

That is the average over everything with text, famous hand-made places included. For the places that our generator will build, vanilla offers less: a small dungeon (DR) has a median of 1 text of its own with 27 words, a medium site (RL) 3 with 270, a large location (LC) 5 with 600.

### 2.4 How the player learns it

| Stories with cause and outcome | Starfield | Older games |
|---|---|---|
| Mosaic: pieces from several objects, in any order | 48% | 29% |
| Result first, then the causes | 25% | 9% |
| One terminal or diary carries nearly everything | 13% | 36% |
| Told in order along the way | 7% | 8% |
| A late piece turns the meaning | 6% | 3% |

**Where on the way** (74 to 79 such stories in interiors with a measured walk; 0% is the entrance, 100% the goal; middle values):

| First text of the story | Everyday life | Crisis | Discovery | Useful hints | Warnings | Cause | Death | Last text that explains something |
|---|---|---|---|---|---|---|---|---|
| 41% | 64% | 73% | 74% | 80% | 83% | 88% | 92% | 92% |

So **the reason comes last**, and a fifth of all story texts lie at or beyond the goal. They also lie to the side: in Starfield's dungeons 59 m from the main way, where the floor itself is 27 m away on average; in the older games 13 to 27 m. Curiosity is the price.

**The order is left to chance.** Notes that belong together and are numbered lie in reading order in 22 Starfield pairs and in the wrong order in 23. The other games are no better.

### 2.5 How the texts carry it

- **Forms** (Starfield, texts at coded places): diary 17%, log 16%, letter 14%, office note 9%, transcript 6%, report 5%. People writing to themselves or to one reader make up almost half.
- **Who writes:** leaders 14%, computer systems 13%, scientists 11%, criminals 9%, workers 9%, several people at once 10%. Families 3%, children 1%.
- **Tone:** flat or official 30%, angry or weary 16%, humour of all kinds 13%, dread 7%, tenderness 6%, grief 4%.
- **Reliable?** 77% are. In 15% the writer does not see what is coming, and the reader does. That is the engine of dread. Official language hides something at 16% of the places. **Almost nobody lies**: under 0.5% of texts.
- **Humour** sits beside the horror, not instead of it: at 37% of Starfield's story places a petty everyday detail stands next to the disaster.
- **Evidence:** at 21% of them a body can be matched to a writer. At 25% somebody's last words are found.

### 2.6 What good ones have that weak ones lack

Mean difference in quality score (1 to 5) between places with and without a trait. The same reader gave both, so take the order seriously, not the decimals.

| Helps most | | Hurts most | |
|---|---|---|---|
| A late piece turns the meaning | +1.3 | One object tells everything | -1.1 |
| Same event seen by different people | +1.1 | Only daily life, nothing at stake | -0.8 |
| Somebody is transformed (possession, mutation, a new life) | +1.1 | No cause | -0.8 |
| It gets worse step by step | +1.0 | The writers are alive and nothing happened to them | -0.6 |
| The reader knows more than the writer | +0.9 | The outcome is never told | -0.5 |
| A voice one would recognise | +0.9 | A crime job and its pay list | -0.5 |
| Objects refer to each other | +0.9 | The player gets nothing | -0.5 |
| A hard choice | +0.9 | | |
| Something named in a text stands in the place | +0.7 | | |
| A petty detail beside the disaster | +0.7 | | |

**The strongest, by reference:**

| Place | What makes it work |
|---|---|
| New Vegas, Vault 11 (`Vault11`) | an election that nobody wants to win; the last recording changes everything before it |
| Fallout 4, Wilson Atomatoys (`AtomatoysCorporateHQ01`) | guard, heir and designer each hold one part |
| Fallout 3, Little Lamplight and Vault 87 | two stories through one wall |
| Oblivion, Dire Warren (`XPDireWarren0`) | two diaries; she calls for help, he takes it for a memory |
| Skyrim, Ruunvald (`DLC1Ruunvald0`) | the possession shows in the writing before anybody names it |
| Starfield, derelict `SE_KT10` | a joke in the voice registry decides who dies |
| Starfield, derelict `SE_KT08` | a dying crew writes eulogies for each other |
| Starfield, derelict `SE_KT07` | the robot with a nickname is still on patrol |
| Starfield, Legacy (`LC107Legacy01`) | two crews die on one ship, decades apart, and the two stories mirror each other |
| Starfield, `OE_Civilians_Story_Colonists_01` | a child's pirate log, and there is a real treasure. A civilian place needs no corpse |

**Weak ones**, for contrast: `DR007ListeningPost` (a week of kitchen plans, nothing at stake), `OESF004World` (nine bodies and one vague note), `RL040World` (six bodies, and two slates of a few lines that do not say what killed them).

### 2.7 The most useful finding: the derelict ships

Starfield's best small stories are not in its dungeons but on its derelict ships. They use the same props and the same engine. What differs is the recipe.

| | Derelict ships (23) | Small dungeons, DR (20) | Medium sites, RL (21) | Large locations (58) |
|---|---|---|---|---|
| Quality, mean | **3.8** | 2.8 | 2.6 | 3.3 |
| Cause and outcome can be pieced together | **96%** | 45% | 67% | 78% |
| Texts and words (medians, coded places) | 3, **798** | 3, 242 | 3, 254 | 4, 764 |
| A body can be matched to a writer | **78%** | 17% | 29% | 13% |
| The reader knows more than the writer | **87%** | 56% | 71% | 64% |
| Last words are found | **65%** | 17% | 29% | 27% |
| Same event seen by different people | **48%** | 22% | 29% | 47% |

**The recipe:** four to six people with names. Three to six texts, about 800 words together. Each body carries its own slate. The writers speak about each other. Cause and outcome can both be found. Often one mechanism with a rule that somebody breaks. That is the target for every outpost of ours, and it fits into 12 rooms.

### 2.8 Where vanilla leaves room

| Gap in vanilla | Measured | Our answer |
|---|---|---|
| New occupants do not notice the old story | 93% of 106 places | attitude and check ST16 (section 5) |
| The story stands still, unless a quest changes it | no system for later chapters | section 6 |
| Order left to chance | 22 to 23 | rooms every player must pass (4.5) |
| Nothing gained by understanding | 37% of places | a reward in every story (ST14) |
| Nothing to finish for the dead | "a promise" at 2% | deliver, bury, report, repay |
| Nobody lies | under 0.5% of texts | one false text where the story allows it, exposed by an object |
| No one came after | later visitors write 2% of texts | repair crews, new holders, responders, relatives |
| Small sites are thin | 27 words | the recipe above |

## 3. Starfield's voice and lore

This section is the style guide the writing has to follow. Every number is measured on the game's own text (DATA); every rule marked "check" is one a program can test.

### 3.1 The basic register

Starfield writes like a present-day American workplace that happens to be in space. That is the most important fact for the voice: the setting is exotic, the people are not.

| Measure | Starfield | Fallout 4 | Skyrim |
|---|---|---|---|
| Words per sentence | 9.6 | 8.6 | 13.5 |
| Contracted forms ("don't") where possible | 77% | 83% | 55% |
| Swear words per 1,000 | 1.2 | 2.2 | 0.2 |
| "I" per 1,000 | 25 | 23 | 14 |
| Exclamation marks per 100 sentences | 4 | 4 | 3 |

- Openings are plain. 11% start with a greeting line and 6% with a From/To/Subject block; the rest begin with the matter itself. 27% end with a short signature.
- Swearing is mild and comes from people under stress: "hell", "damn", "ass", "shit". The f-word appears twice in all written text (check: never).
- Future vocabulary is thin and always casual: creds, rook, grav jump, spaced, digipick, contraband, Chunks, TerraBrew, the Well, the Key. One or two such words per text are enough. Ten make a parody.
- Humour is deadpan and comes from the gap between a petty subject and a deadly place: stolen snacks, sweat, vending machines, bad coffee.
- Nobody explains the world to somebody who lives in it (check: no text defines a faction, planet or device for its own members).

### 3.2 Voice by group

"Contr." is the share of contracted forms, "swear" is per 1,000 words, both from written texts. The numbers for crews, scientists and settlers come from the texts at coded places.

The writer's role matters as much as the group. At the coded places leaders write 10-word sentences and contract 74% of the time, clerks 65%, workers 85%, security staff 83%; family members use "I" twice as often as leaders; computer systems never do.

| Group | Contr. | Swear | How they write | Words and habits | What they avoid |
|---|---|---|---|---|---|
| **United Colonies, Vanguard, SysDef, MAST** | 78 | 0.6 | From / Subject / Date blocks, status lines, few "I". Official language covers fear | ranks, "citizen", "requested", "confirmed", case numbers, MM/DD/YYYY | jokes in official channels; private slates may be funny |
| **Freestar Collective, Rangers, militia** | 86 | 0 written, 2.7 spoken | Plain, warm, short. Letters home. Self-reliance as pride | marshal, deputy, ranger, the Stretch, "ain't" in speech, first names | bureaucratic tone |
| **Ryujin and other companies** | 78 | 0.4 | Titles in signatures, HR euphemism, deadlines | "please see", "regards", project names, "assignment", budget words | admitting fault in writing |
| **Mining, farm and factory crews** | 86 | 2.1 | "Hey guys", group notices, complaints, shift talk | supervisor, shift, contract, creds, "listen up", RE: chains | big words, theory |
| **Scientists** | 71 | 0.4 | Numbered logs, excitement, then doubt | specimen, sample, project names, "Dr." | certainty at the end |
| **Settlers and families** | 79 | 1.6 to 2.3 | Letters, lists, children's notes, jokes that fall flat | crops, neighbours, birthdays, chores | heroics |
| **Crimson Fleet** | 91 | 5.2 | To somebody, about somebody. Threats as jokes, boasting, feuds, constant talk of shares | the Key, the Fleet, cut, rook, marks, boss, captain, SysDef, creds | plans written by committee; politeness without mockery |
| **Spacers** | 88 | 3.6 written, 20 spoken | Short, resentful, greedy. Rarely write at all; mostly recordings and scrawl | score, crew, "they call us scum" | structure, long texts, loyalty |
| **Ecliptic** | 92 | 1.7 | Contract number, client, target, authorisation. Dry asides by people who are not paid to ask | personnel, contract, authorised, commander, "out" at the end of a message | idealism, chatter in official messages |
| **House Va'ruun, Zealots** | 53 | 0.4 | Formal, few contractions, faith in every decision | the Great Serpent, the Promised, the accursed, "must", "shall", houses, ministries, Revolution and Day dates | slang, irony about the faith |
| **Terran Armada** | 80 | 0.3 | Recon log and order style; behind it lonely private notes | order, unity, Terran, subject, unit, receiver lines | doubt in official texts; it belongs in private ones |
| **Trackers Alliance** | 85 | 0.7 | Case notes about people, longer sentences (11 words) | bounty, tracker, agent, target, "brought in" | sentiment |
| **The First** | 84 | 0 | Veterans' and farmers' talk | cavalry, justice, the old war | use only if the holder table ever contains them |
| **Derelict crews** | 88 | 1.3 | The most intimate voice in the game: "I" 39 per 1,000, crew names, last words | captain, crew, oxygen, drive, home | exposition |

Words measured per group: Spacers 275, Freestar 813, The First 1,288, Ecliptic 1,759 and Trackers 2,738 are too few for firm numbers, so take their rows as guidance only.

### 3.3 Formats

| Medium | Vanilla length in words (10% / half / 90%) | How it looks | Our target |
|---|---|---|---|
| Slate | 15 / 68 / 165 | Title, optional left and right header line (author, company, date), body | 40 to 165 |
| Terminal page | 7 / 42 / 124 | A menu of short labels; each opens one page. Several pages by several people is the norm | 20 to 120 per page, 2 to 5 pages |
| Audio log | 70 / 132 / 270 | `Name: line` (178 of 179). Sounds in asterisks, used in 28 of 179 | 90 to 270 |
| Leader's order, notice on a door | 10 to 60 | Imperative, signed | 15 to 90 |

Vanilla already ships transcripts without a recording: "Voice Audio Transcription" stands as a header on 16 slates. That is the model for audio logs without voice acting (decision S8).

### 3.4 Dates and names

- **Most texts carry no date** (10% do). Default: none, or relative time ("week six", "since the ship left"). Check: a date must lie inside the chapter it belongs to.
- When a date is used: UC and companies MM/DD/YYYY; handwritten "Month D, YYYY"; logs and case files MM.DD.YYYY; Va'ruun "Revolution n / Day n"; stations "Day n" or "Entry n". Never day before month, never ISO (0 in the game). The game starts in May 2330.
- **Names** come from every culture of Earth, mixed freely in one crew, usually first name and surname, nicknames among pirates and miners. Check: no name used by a person in the game (1,946 name words are on the block list), and no name used twice in the library.

### 3.5 What Starfield never does

- No message crosses between star systems faster than a ship. The game says so in dialogue (`DialogueUCTheDen`), and the only exception is a secret Terran Armada experiment (`SFTER_Terran_AudioSlate05_FTLComms`). So news arrives by courier, late, or not at all. This is a gift for stories: every order is old when it arrives.
- No intelligent aliens, no talking animals. Creatures are animals.
- No cryosleep or stasis (0 mentions in all text).
- Robots are not counted as people by law, even if somebody treats one as a friend.
- Earth has been dead for more than a century. People speak of it, nobody lives there.
- Mechs and bred war animals have been banned since the war's end in 2311; finding one is a secret, a crime or a relic.
- No real brands, no real politics, no game terms ("level", "loot", "respawn"), no reference to the player as a chosen person.

### 3.6 Lore rules as machine checks

| Check | Rule | How it is tested |
|---|---|---|
| L1 | Nothing is older than it can be: no Ranger before 2231, no Crimson Fleet before 2241, no Vanguard before 2315, no Colony War veteran who is too young | dates and ages in each document's fact list, against the timeline below |
| L2 | No instant contact between systems | term list plus the fact list: any "news from another system" needs a ship, a courier or a delay |
| L3 | No cryosleep, no intelligent aliens, no banned technology without a reason | term list, reason field required |
| L4 | A group's words only in that group's texts, or in texts about them | vocabulary table per group, both directions |
| L5 | Company, place and ship names: either on the list of real game places with correct faction and system, or new and unique | name lists |
| L6 | Physics of the place: no open air where there is none, no storm on an airless moon, no "outside without a suit" | biome and planet fields against tagged statements |
| L7 | Style limits: sentence length, contraction share, swearing, "I" rate within the group's measured range | numbers per text and per batch |
| L8 | No game terms, no real brands, no emoji, no day-first or ISO dates | term list |
| L9 | Money and quantities plausible: credits, crew size, days of air and food | ranges per kind |

**The timeline to check against** is the game's own (loading screens `LS_LoreTimeline01` to `16` and `SFBGS001_LS_History01` to `08`; DATA). Only the year of New Atlantis, 2160, comes from a book in the game. Fan wikis give some years differently, and one terminal in the game holds a child's homework with wrong dates on purpose, so no other source counts.

| Year | Event | Year | Event |
|---|---|---|---|
| 2160 | New Atlantis founded | 2240 to 2263 | Serpent's Crusade |
| 2161 | UC opens the colonisation of other worlds | 2241 | Crimson Fleet |
| 2176 | Neon | 2275 | Constellation |
| 2188 | Freestar alliance: Cheyenne and Volii | 2307 | Ryujin's neuroamps |
| 2191 to 2193 | the Archimedes reaches Kavnyk; Dazra founded | 2308 to 2311 | Colony War |
| 2196 to 2216 | Narion War | 2315 | UC Vanguard |
| 2203 | Earth uninhabitable | 2330 | the game begins |
| 2231 | Freestar Rangers | | |

## 4. The story algorithm

### 4.1 The idea in five sentences

A site's story is a short **chronicle**: who was there, what happened on which day, and why. Everything the player can find is a trace of one of those events: a body, a barricade, a slate, a missing rifle, a room nobody enters. So props and texts cannot contradict each other, because both come from the same list. The sentences are written offline, whole and by hand or AI, never glued together in the game. The game chooses a story that fits the place, gives it rooms in the order in which the player will walk, and keeps extending the chronicle as the site changes hands.

This follows the closest research I found. Michael Cook built two small games the same way ("Generative Forensics", IEEE CoG 2020, WEB, read) and names two traps. In a ruined village, objects that no event had caused led players to wrong conclusions. In a research station in space, a player saw through the clockwork on the second visit and found it "mathematical". Hence two rules here: nothing meaningful without a cause (check ST5), and sentences by an author, not by a formula.

### 4.2 Inputs

| Input | From | Used for |
|---|---|---|
| Room graph, main line, gates, keys, one-way edges, secret and hidden edges | layout core (plan 4.1) | what every player must pass, what comes before what |
| Rooms, classes and slots (`story`, `key`, `secret`, `spawn`) | module data (plan 3.2) | where a document, body or prop set can stand |
| Purpose, builder, holder history, condition, damage mask | site record (plan 5.5) | which stories fit; which chapters exist |
| Zone history: peaceful, contested, militant; authority | war layer, DESIGN Phase 5a | who may live here, how a civilian chapter may end |
| Biome, planet, air, day length | planet data | physical facts in the texts |
| Site seed, chapter number | core | every choice (PCG32, integers only) |
| Stories already used in this save, traits of the 200 most recent sites | save record | no repeats (4.4) |

### 4.3 The story pack

> **Replaced by section R.** Stories are no longer written as packs. Kept as a record of the first version.

A pack is the unit that is written, checked and shipped. One pack holds everything about one story:

| Part | Content |
|---|---|
| **Fit** | purposes (mine, depot, lab, relay, farm, military), builders, sizes, zone states, planet needs, rooms it asks for, whether it needs a closed side room or a lower level |
| **Cast** | 2 to 6 people: job, want, fear, secret, what becomes of them, how they talk. Fixed names |
| **Events** | 6 to 14, each with day, place, people present, and the event that caused it |
| **Documents** | 6 to 9 for the main story. Each has a writer, a day, a reader it was meant for, a medium, room classes and slot kinds, its beats, **what the writer knew at that moment**, whether it lies, and what must have been read before it |
| **Traces** | 3 to 9 prop sets, each tied to an event and, if useful, to a document |
| **The object everybody remembers** | one thing that later people talk about (in my sample: a framed laboratory sheet) |
| **Later chapters** | two texts for each kind of holder that is likely here, texts for damage, repair, evacuation, protection and return |
| **What the player gets** | key, hiding place, warning, unique item, a living person, or something to finish for the dead |
| **Behaviour** | what living people do about it: dig, avoid, mourn, guard, joke |
| **Traits** | for the distance rule: archetype, second archetype, cause, ending, roles, reveal, devices, prop sets |

About 16 texts per pack, 1,100 words.

### 4.4 Choosing a story

> **Replaced by section R.** Stories are no longer written as packs. Kept as a record of the first version.

1. **How much story** depends on size. Not every site should have one: quiet places make the others count, and vanilla leaves many places silent too.

| Site | Rooms | Full story | Vignette | Traces only | Old documents | Documents of the people there now |
|---|---|---|---|---|---|---|
| Outpost | 10 to 14 | 60% | 25% | 15% | 3 to 5 | 1 to 2 |
| Facility | 18 to 34 | 75% | 20% | 5% | 5 to 7 | 2 to 3 |
| Complex | 38 to 55 | one, plus 1 or 2 vignettes in other zones | | | 8 to 11 | 3 to 4 |
| With a lower level, 60 to 90 | | one in two parts, plus 2 or 3 vignettes | | | 12 to 16 | 4 to 5 |

For comparison (DATA): a vanilla small dungeon has a median of 1 text with 27 words, a medium site 3 with 270, a large site 5 with 600, a derelict ship 3 with about 800.

2. **Filter**: fit, zone rule (6.5), never the same story twice in one save while an unused one fits, no story with the same archetype and cause on the same planet or among the last 20 sites, story distance at least 50% (7.3).
3. **Pick** among the rest, preferring the most specific fit. Two sources found that rule by experience: generic pieces crowd out the good ones unless specific ones win (Ruskin, GDC 2012; Kreminski 2019; WEB, helper).
4. **Place** it. If it does not fit, try the next, at most eight. Then a vignette, then traces only. The story can never block a site.

**Rooms and story together:** see R3, which also corrects the number that stood here.

### 4.5 The player's order

Distance from the entrance does not control the order in which players find things. In Starfield, numbered notes that belong together lie in reading order in 22 pairs and in the wrong order in 23 (DATA). The other games are no better. Only two things really control order:

| Strength | Meaning | Use |
|---|---|---|
| **Forced** | the document carries the key or the knowledge that opens the next part | the turn, once per story at most |
| **Passed** | its room lies on every possible way to the later room | set-up before answer |
| **Near** | only closer to the entrance | mood, extra voices |

The core computes the rooms that every player must pass, with keys taken into account: 3 to 5 before the boss in outposts, 6 to 10 in facilities (TEST). So three to five steps of a story can be guaranteed even in a small place. Everything else must make sense in any order.

The shape that works best (2.4, 2.6, 2.7), turned into placement rules:

1. **Result first.** Within the first third the player sees something that is wrong and unexplained.
2. **Stranger before clearer.** The first document gives a person, not an explanation.
3. **Three clues for every fact the story needs**, of at least two kinds (text, object, behaviour), in different rooms.
4. **The answer late**: passed or forced, at or after 70% of the way, never in a secret room.
5. **One last page in the secret room**: it changes how the story feels, but nobody needs it to understand.

### 4.6 The trace grammar

A trace is written as *who did what, with what, where, and what later people did about it*. All forms below exist in the game's own data (DATA, counts of placed references), so nothing new has to be modelled.

| What it says | Game forms | Placed in vanilla |
|---|---|---|
| Somebody died here | corpse actors by job and age: `Loot_Corpse_<job>` in dusty, fresh and frozen versions, `REOverlayCorpse` | 3,272 |
| Somebody dealt with the dead | body bags; memorial bricks and patchwork; incense, candles; rock cairns | 176; 273; 266, thousands; 2,058 (most of them trail marks) |
| Violence | blood splatters and smears (fresh and dried), handprints, bullet and scorch marks | about 3,400; 484; 1,927 |
| They tried to keep something out, or in | `BarricadeGen_*`, `DoorBarricade02`, sandbags | over 1,250 |
| It was an animal | claw marks, hive matter, egg sacs | 399; thousands; about 480 |
| They stayed longer than planned | sleeping bags outside the bunk room, empty food packs, counting strokes on a whiteboard | 70; many; 1,994 line decals |
| They left in a hurry | meals on tables, open lockers, bags by the door | from ordinary clutter |
| Who holds it now | Crimson Fleet marks and spray letters, Va'ruun banners, company signs | see below |
| It is being repaired | scaffolding, welders, toolboxes | 100; 156; 216 |
| Something was sold, taken or used up | empty weapon racks, empty shelves, open crates | 178 empty racks |
| A family lived here | children's drawings, plush toys, picture frames | hundreds; 733 digital frames |

**Ready-made scenes do not exist.** The game has 15,117 pack-ins (prop groups), 6,993 of them in use, and going by their names none is a story scene (DATA). They furnish: desks with clutter (62 kinds), office shelves, open lockers, scaffolding, weapon racks, trash papers, children's drawings. Bodies, blood and barricades are placed one by one, by hand. So the trace groups have to be ours: about 60 small arrangements of vanilla objects for the prototype ("a meal left in a hurry", "somebody slept behind the pumps"), each with 2 or 3 variants, a cause it can stand for and the slot kind it needs.

**The site can write.** The game ships complete sets of letters as ordinary objects, and the generator can spell with them at run time, with no new texture and no text record:

| Set | Characters | Placed in vanilla | Use |
|---|---|---|---|
| `AlphaKit_Flat_LetterUpper_*` | A to Z, digits, symbols | 5,311 letters | company board at the gate, room signs, a name crossed out by the new owner |
| `Proj_DecalCrimsonFleetGraffiti_Letter_*`, red and white | A to Z, apostrophe, arrow, credit sign | 2,870 letters in 93 cells | what pirates and Spacers spray: warnings, insults, a claim over the old sign |
| `Office_WhiteBoard_Alphabet_*`, `_Numbers_*`, `_Symbols_*`, 123 line and doodle decals | upper and lower case, digits | 1,821 characters | shift lists, birthdays, days since the last accident, food left, a message to whoever comes next |
| `SFBGS001_Handwritten_*`, `SFBGS001_VarSignLetter_*` | letters, digits, symbols | 1,600 | handwriting and Va'ruun signs, only with Shattered Space |

Words on walls are the cheapest strong medium there is: seen while walking, true to the current state (the whiteboard can show the real number of guards), and vanilla uses them by hand only. Limits: capital letters without accents, a handful of words, English in every language, as vanilla does it. Every sprayed word must come from the pack or from a checked list.

Rules for every trace:

- **It has a cause** in the chronicle and an age. Blood is fresh for a day and brown after a week. The takeover clean-up of the plan removes it. An old stain that stays is a trace the story chose, in a place where nobody cleans: under a crate, in a corner, behind a closed door.
- **It stands where it would be.** A cup needs a table; a body has the slate that explains it on it or beside it. Vanilla's best places do exactly this: on the derelict ships 78% of the stories let you match a body to a writer. Across all of Starfield's dungeons a body lies within three metres of only 13% of the texts.
- **Ordinary things stay ordinary.** Beds match the number of people, chairs match plates. Then the one thing out of place is a clue. (Players in a study named the single odd object more often than any other: Smith Nicholls and Cook 2023, WEB, helper.)
- **One trace per room carries the story**, the rest is background.

### 4.7 Documents, keys, secrets, the boss

- **A document lies where its writer or its reader had it**: on the body, in the locker, on the desk it was typed at, pinned where the order had to be seen.
- **Keys get a reason.** The layout decides which room holds the key; the story decides why it is there: in the pocket of the one who fled with it, taped under the desk of one who planned to leave, confiscated, traded for medicine, left for somebody who never came. The hint text exists in variants for the slot kinds desk, locker and body, and the story asks for the room class it names, so a fixed sentence is always true (check ST7).
- **The boss knows something.** The boss room holds the present holder's view of the old story: the framed sheet, the confiscated diary, the thing they dug up.
- **Rewards are promises kept.** At 37% of Starfield's story places the player gets nothing for understanding the story. Ours always give at least one thing: a key, a hiding place, a warning that saves health, a name to report, a person to free (check ST14).

### 4.8 Large sites and lower levels

- Zones get their own small stories; the main story crosses them. A complex with one story spread over 50 rooms would be too thin.
- With a lower level (plan 12.9) the story has two halves. Above ground: at least two traces that something is wrong, none that says what. Below: the cause. The document that opens the lift belongs to somebody who went down.

### 4.9 Determinism and saves

- Integers only, one random stream per decision, packs sorted by number, no floating point, no dependence on play order except the two stored lists (used stories, recent sites). Same seed and same history give the same site on every platform.
- **The story number is stored in the site record**, not re-derived. So adding packs in an update never changes a site that exists.
- Form numbers of texts are never reused or removed, because players carry slates in their inventory.
- A document that the player took is a bit in the site record. It never comes back.

### 4.10 What I tested

I built the structure of this engine as a small Python model (`story-opus/proto/`), with synthetic room graphs that follow the plan's rules, five original story plans, up to eight chapters of history, the people rule and the peace rule, and a separate checker that knows nothing about the generator.

| Test | Result |
|---|---|
| Stories placed in 1,000 outposts and 1,000 facilities, five stories each | 98.8% and 100% of sites got a story; a single story fits 97 to 98% of outposts and 74 to 100% of facilities |
| 10,000 finished sites with 1 to 8 chapters (2,000 room graphs, 5 stories, 3,753 different histories), checked by the separate checker | 0 rule breaks |
| 27,638 faults planted in correct sites, 25 kinds (a note by a dead person, a body among calm people, civilians left in a war zone, a note that is not written yet...) | all found, every one by the rule meant for it. Raids on civilians are rare, so 400 such histories were tested separately, with the same result |
| 43,830 visits soon after a change (0 to 40 days) | 0 rule breaks, nothing from the future |
| Old items stay where they were when a chapter is added | 8,484 of 8,484 |
| Time for a full replay of a site's history | about 1.3 ms (outpost) and 3.6 to 3.9 ms (facility) in Python; compiled code will be far faster |

The model also caught real mistakes in my own work: a slate dated before the event it mentions, a note of living people in a room that had just collapsed, a body whose explanations had all been cleared away. Reading it beside the plan brought up one more: notes that a player could have read before they were written (6.7). That is the best argument for the separate checker: such faults are invisible when one reads the texts one by one.

Not tested: real module geometry, real prop placement, prose quality in the game.

### 4.11 How this fits the plan

| In PLAN-PROCGEN | With the story layer |
|---|---|
| **Story sets** of cause, trace and consequence, 1 to 3 per site (4.6) | They stay, as the smallest unit. A vignette is one set; a full story links several and adds documents |
| **C9**: one set per 6 rooms, no empty room without a trace (4.8) | Stays. "Traces only" (4.4) means sets without documents, not bare rooms |
| **Re-dress or module swap** when a room fails the concept pass (4.8) | Rooms with a document, a key hint or the story's main object keep these; the rest of their dressing may change. Then the ST rules run again, as X3 does |
| **A takeover removes** bodies, blood and loose things (5.5) | Stays, except for the closed room (5.1). An old slate does not survive by itself: the story engine places the one or two old texts again with the new dressing, without those that the player took |
| **`dress_seed`**, rolled again at each takeover (5.5) | Only for background dressing. The story number and the chapters never depend on it |
| **`prev_holder`, `holder_changes`** (5.5) | Stay as they are. The chapter list (6.6) holds the longer history and is written at the same moment |
| **`over_builder`**: remove, deface, ignore (5.5) | Decides about signs. The attitudes in 5.2 decide about the story |
| **Reasons for a lower level** need two traces above and the consequence below (12.9, X3) | Packs marked for a lower level bring exactly that (4.8) |
| **V9** (4.9) | Unchanged for buildings. 7.3 is the same idea for stories |

## 5. The story and the people who live there now

marth's rule: the story must fit the site's current living state. If a story relies on dead bodies, the people there cannot walk around as if nothing had happened.

Vanilla breaks this rule almost everywhere. In 106 coded places where later occupants live on top of an older story, 93% show no sign that the occupants know about it. At `RL040`, for example, a Crimson Fleet crew occupies a plant with six bodies and two slates of the dead, and nothing shows that they noticed. This is the largest single gap in vanilla storytelling, and closing it is the clearest way to be better than vanilla.

### 5.1 Two time layers

| | What happened before the present holder | What is happening now |
|---|---|---|
| Told by | old documents, dried stains, repaired damage, closed rooms, old signs under new ones, things reused for another purpose | living people, their notes, their work, fresh traces, words on the whiteboard |
| Bodies | only where a later holder could not or would not reach: a closed room, a collapsed part, the pit, outside. Everything else was cleared at the takeover | only after a fight that is part of the present, with a reaction |
| Tense | past, signed by people who are gone | present, signed by people the player can meet |
| Changes | fades with every new holder (section 6) | changes with holder and condition |

**A closed room is a time capsule.** Whatever is behind a locked or blocked door stays exactly as it was. That is why the engine asks the layout for one side room that can be shut: it lets a site with calm occupants still have one untouched scene, with a reason why nobody cleaned it up. It is the only exception to the clean-up at a takeover (plan 5.5).

The player must be able to see that scene, or it is wasted: a lock that a digipick opens, a window, a vent, or a gap in the rubble. Once the player has opened the room, the next holder finds it open and clears it like any other. Some holders open it themselves: 20% of takeovers and 60% of repairs in my model.

### 5.2 What the holder did about it

Every trace carries the holder's attitude. The default depends on the holder type and can be overridden by the story:

| Attitude | What the player sees | Typical for |
|---|---|---|
| **Removed it** | clean floor, a lighter patch, a stain under a crate, a line in the work log | UC, companies, Ecliptic |
| **Sold or reused it** | company crates as card tables, the dead man's jacket on a living pirate, empty racks | Crimson Fleet, Spacers |
| **Ignores it** | rubbish and old blood in unused rooms, paths worn around it | Spacers |
| **Closed it off** | barricade, weld marks, a sprayed warning, everybody walks the long way | anybody who is afraid of it |
| **Honours it** | candles, stones, a grave outside, a name on the wall | Va'ruun, settlers, Freestar, a returning garrison |
| **Profits from it, or caused it** | their own notes say so, uneasily or proudly | the interesting ones: the present holder is part of the story |
| **Believes the wrong thing about it** | a rumour, a warning that is not true, digging in the wrong place | the best source of humour, and of dread |

At least one text or one habit of the present occupants must refer to the old story in every site that has both (check ST16). That one rule closes the gap named above.

### 5.3 Live storytelling: what exists and what we can drive

| Vanilla provides (DATA) | Count | What it can say |
|---|---|---|
| Activity markers: inspect, search the floor, sweep, kneel, weld, repair, read a slate, stand guard, sit wounded, mourn, pray | 63,221 placed furniture and activity markers of 917 kinds; for example inspecting 1,117, reading a slate 589, sweeping 474, searching the floor 351, praying 137, mourning 35 | a person working at the thing the story is about |
| Overheard conversations (4 to 5 lines, two people, one trigger, no script) | 22 quests in dungeons | the present holder talking about the past |
| Generic voice lines: idle, sees a body, search, alarm, retreat, trespass | 260 to 631 lines per human group, 121 for robots | reactions |
| Ambush positions, sleeping, eating, guard patrols | thousands | tension, daily life |
| Wounded people, captives | 454, 484 markers | a living person at the end of a story |

Such scenes are rare where our sites would stand: 3 in all of vanilla's small dungeons and 12 in the medium ones, against 166 in the large hand-made locations. A few are enough to make a site feel written.

**Depth, with effort and quality.** Each level includes the ones above it. Effort is agent work, my estimate (INFERRED), given as output tokens and the writing time that follows from them; reviews and tests in the game come on top.

| Level | What the player notices | What it takes | Effort | Quality and risk |
|---|---|---|---|---|
| **L0 Placement** | People stand where the story lets them. Nobody lives with a corpse. Rooms are avoided for a reason | room flags from the story engine, checks ST4, CH2 | part of the engine | Needed in any case. No risk |
| **L1 Work and habits** | Two pirates dig in the pit, one sits with his back to it. Somebody sweeps glass after the raid. A guard stands at the welded door | activity markers in modules, chosen by the story ("behaviour" in the pack) | about 40,000 tokens (5 minutes of writing) plus marker data for the modules | Large gain for little work. Low risk: vanilla forms |
| **L2 Voices that already exist** | Fitting vanilla lines at the right time: someone notices a body, wakes, warns | choose voice sets, set conditions; no new recordings | about 60,000 tokens (7 minutes) | Medium gain. The lines are generic, so never use them for story facts |
| **L3 Two people talk about it** | A conversation of 4 to 6 lines between two occupants, once, when the player comes near | own scenes and lines; see voice below | about 150 tokens per line, plus one scene template and its test | Very strong when voiced, because the player hears that the present knows the past |
| **L4 Things happen while you are there** | The repair crew finishes a room. A courier ship lands. A captive asks for help. The people of the site are attacked by the next holder | events from the war layer, scripted once per type | about 300,000 to 600,000 tokens for five event types (36 to 72 minutes of writing), and long testing | The strongest level, and the one with the most ways to break. Build one event type at a time |

**Voice for L3.** Four ways, best first: volunteers record (best, slow, and needs written consent); subtitles with a short generic sound (works at once, looks unfinished in close-up); synthetic voices for robots and loudspeakers only, where a machine voice is right; synthetic human voices (not recommended: contested, easy to hear, and the disclosure tag would then cover voices too). Nothing here may use recordings from the game (decision S8).

**My recommendation:** L0 and L1 from the first build, L2 with the first public version, one L3 scene per story for the best 30 stories when volunteers exist, L4 one type at a time with the war simulation, repair first.

### 5.4 Steps that start when the player advances

The site knows its room graph, so "the player enters this room" is a reliable trigger, once per visit and recorded in the site record. Useful steps, all optional and never needed to understand the story:

1. Overheard talk one room before the scene it is about.
2. An alarm that changes the present: lights, doors, people leave their work.
3. The person who avoided the closed room now runs into it.
4. A captive or wounded survivor who knows the last fact.
5. After the boss: the radio message that nobody is left to answer.

Rule: a step may add to the chronicle, but it may not change the past.

## 6. A story that goes on

marth: when a site changes hands, or goes through damage, repair, use and abandonment, the story should go on too.

### 6.1 The site's history is a list of chapters

Each change adds one chapter. The visible site is worked out from the whole list, every time in the same way, so nothing has to be saved except the list. A chapter has its own layer: objects, texts, living behaviour. When a new one begins, older layers fade.

### 6.2 What each change does

| Change | Adds | Keeps | Replaces | Removes | Live |
|---|---|---|---|---|---|
| **Founding** | the builders' story: 3 to 9 texts, 3 to 9 traces | | | | |
| **Takeover by force** | the new holder's order (day 2), a note about what they found (day 9), signs sprayed over the old ones, bullet marks | building damage, closed rooms, one or two old texts that somebody had a reason to keep | signs, whiteboards, guards, lights | bodies and blood outside closed rooms, the loser's live notes | new garrison; somebody uses the old crew's things |
| **Moving into an empty place** | the same without a fight; wonder instead of threat | more of the old layer, because nobody was in a hurry | signs | what is worth selling | |
| **Damage** (raid, accident, storm, creatures) | a short report on the day, a personal note the day after, fresh scorch marks, perhaps a collapsed room | everything else | | | tired people, wounded in the infirmary, guards doubled |
| **Repair begins** | a work order, scaffolding, and **what the crew found** when they opened a wall | | damaged surfaces | the damage notes | crews at work, no traps |
| **Repair ends** | a plate or a line in the log; a lighter patch on the wall | the building's scars as repaired places | scaffolding | work notes | normal life |
| **Withdrawal, abandonment** | the last order, a note by someone who did not want to go | everything that was not worth carrying | | people, their valuables | silence, later animals |
| **Evacuation of civilians** (6.5) | the authority's notice, a last private note, a child's note, meals on the table | the household | | people, and nobody is dead | |
| **Protection by an authority** (6.5) | the sergeant's standing order, a resident's opinion about soldiers in the canteen | the household | | | guards among civilians |
| **Return of the same group** | someone who knew the last crew writes to them or about them; a grave, a search for a lost thing | what the group left | the enemy's signs | the enemy's notes | a person stands at the grave |

Repair is the best storyteller of all, because workers open what others closed. When they do, the body that lay there for years is buried, with a note by the one who found it. How often a repair crew opens the closed room is a setting (60% in my model).

### 6.3 Fading

| Age of a chapter | Texts | Traces |
|---|---|---|
| Present | all | all |
| One change old | 1 or 2, kept for a reason | 2 or 3 |
| Older | at most one "relic", with a reason why it survived | building scars only |
| Behind a closed door | untouched | untouched |

The number of notes stops growing after the second chapter: 4.6 on average after one chapter, then between 6.6 and 8.3 for two to eight chapters. Traces grow slowly, from 3 to 8 (TEST). The place gets older, not fuller.

**Reasons for survival** (each relic needs one): behind a drawer, in a dead man's boots, framed because it looks valuable, used as a shim, too heavy, kept as a joke, kept as evidence, nobody can read it.

### 6.4 The people rule

marth's rule: whoever held a site and lost it is most likely dead. Named people do not simply come back. When the **same** group takes the place back, its new garrison can include people who **knew** the dead. Relatives are unlikely in militant groups, but possible.

| Who the holder is | Comrade | Commander who sent them | Relative |
|---|---|---|---|
| UC military, SysDef, Freestar Rangers and militia | 62% | 30% | 8% |
| Ecliptic | 62% | 34% | 4% |
| Crimson Fleet, Spacers | 74% | 21% | 5% |
| Terran Armada | 55% | 43% | 2% |
| House Va'ruun (faith and House ties count) | 60% | 28% | 12% |
| Companies | 45% (co-worker) | 17% (employer) | 38% |
| Settlers | 35% (neighbour) | 5% | 60% |

These are first values for marth to change (decision S9). Rules and checks:

- **CH3a** Nobody who lost a site by force writes, speaks or appears after that day. Exception: at most one survivor in at most 5% of forced takeovers, marked as such, and only with a reason (was outside, was taken prisoner, was let go by the player).
- **CH3b** "Knew them" links only point to people of the same group who are dead, and only with a relation from the table.
- **CH3c** Over at least 1,000 such links the shares stay within 3 points of the table. (TEST: over 8,000 simulated histories the four militant types that occurred came within 4 points on 146 to 685 links each. The Terran Armada was not in my model.)
- **CH3d** Another group can only speak of earlier people as strangers, from what it found.
- **CH3e** Remains or lost things that a returning person looks for must exist in the site, or a text must say they are gone.
- **CH3f** One dead person lies in one place.

Such links stay rare: 5% of all takeovers in my simulation. That is good. It should feel like an event.

### 6.5 The peace rule

marth's world rule (DESIGN, Phase 5a): settlers and companies live only where it is mostly peaceful. When a zone becomes militant, they are protected by the authority or evacuated, not slaughtered. Raids on them in peaceful zones are rare, and help arrives in time.

For stories this means that **civilian places tell other stories**: daily life, family, work, neighbours, money, an accident, a goodbye, an evacuation, soldiers in the canteen, one bad night and the report of those who came to help.

My model applies the rule to 3,753 different simulated site histories in changing zones. What became of the 1,233 civilian holders in them (a holder can be in more than one row):

| | Share |
|---|---|
| Moved out by themselves, for economic reasons | 38% |
| Evacuated when the zone turned | 18% |
| Put under protection when the zone turned | 10% |
| Driven out by force | 0 |

Of the 221 evacuated groups 40 came back when peace returned. Raids made up 7% of the damage events at civilian places, each with a responder's report. The shares follow from settings that marth can change: evacuation or protection 65 to 35, raids 6% of damage events in peaceful zones and 25% in the short time before the authority reacts.

Rules and checks:

- **PZ1** Civilians move in only while the zone is peaceful.
- **PZ2** Within a set time after the zone turns (60 days in my model), they are evacuated or protected.
- **PZ3** Civilians are never thrown out by force. A militant group that follows them finds the place empty.
- **PZ4** Every raid on civilians has an answer: a report, a patrol, a grave with a name. No raid without a response text.
- **PZ5** A raid costs at most two lives, and they are buried. No bodies left lying.
- **PZ6** A massacre of settlers needs a cause that fits the rule: before any authority reached the system, during the Colony War, or people who refused to leave. At most 2% of civilian stories, and never as a present chapter.

**One consequence for the people rule.** Evacuated people are alive. When peace returns, the same family may come home, with their own names. That is the exception that the peace rule creates, and it gives the generator its warmest chapter: somebody finds their own handwriting on the whiteboard. (Decision S10. I recommend yes. The checker already allows it only for people who left alive.)

Pre-game history follows the same rule: a story that is older than the campaign is chosen by the state of the zone at that time, taken from the system's owner in the game data.

### 6.6 What is stored

Per site: the story number (2 bytes), the chapter count (1 byte) and up to eight chapters of 12 bytes. Per separately entered part of a site: the last chapter shown there (1 byte) and the game time up to which it was filled in (4 bytes, see 6.7). Per save: one bit for each story that has been used.

| Field | Bytes | Content |
|---|---|---|
| kind | 1 | takeover, damage, repair begins, repair ends, withdrawal, evacuation, protection, return |
| actor | 1 | faction |
| pack | 2 | which chapter texts |
| time | 4 | game hour of the change, like the other times in the plan's record |
| flags | 2 | who ended the last chapter and how: player or others, by stealth or open attack, captives freed, leader spared; closed room opened |
| taken | 2 | which of the chapter's documents the player already took |

Seeds are derived from the site seed and the chapter number. No text is stored. After eight chapters the oldest one after the founding is merged into traces. Typical size: 3 + 3 x 12 + 5 = 44 bytes; at most 114 (eight chapters, three parts). For 2,000 sites that is 90 to 230 KB on top of the planned 0.3 MB, which should still fit the budget for the save step (plan 7.4); the timing must be measured again.

Optional: a list of at most 64 people the campaign remembers (8 bytes each), for a commander who sent two garrisons to their deaths and signs the third order too.

### 6.7 When it is applied

- **Takeovers** follow the plan's clean-up rule (plan 5.5): while the player is away, and at least 24 game hours after the change. **Damage and repair** show as soon as the player is away. If several changes happened, they are applied in order, all at the next visit.
- **Every text and trace appears on its own day.** An order that the captain writes two days after moving in is not there on the first day. So a new holder settles in over about two weeks: first the new sign and the people, then the order, later the gossip.
- **When people leave**, their last texts date from the days before the place was empty, so they are all there at once.
- **The game time up to which a part was filled in is stored.** A save made inside loads the same place, and nothing appears while the player is there. Only L4 events (5.3) happen in view.

### 6.8 The site remembers the player

The flags let the next chapter's texts be true about what the player did: "all of them, in the dark, and the card game still on the table" after a silent attack, a different text after a loud one, another if the leader was let go. Three variants of one line per holder type are enough. I know of nothing like it in vanilla, and it costs almost nothing (decision S7).

### 6.9 Example: one small outpost over five chapters

Based on my sample story (section 10.3 and `samples.md`).

| Chapter | Day | What the player finds |
|---|---|---|
| **1 Founding.** Pell-Corrie Minerals, a mine without ore. Both the geologist and the supervisor secretly faked the samples, each believing the other half was real | -1,200 | the framed lab sheet, the geologist's slate, the supervisor's terminal, the tape in the drill cab |
| **2 Moving in.** Crimson Fleet, place found empty. They believe the sheet and dig | -100 | captain's order, stores terminal with invented ore money, two pirates digging rubble, spray letters over the company board |
| **3 Damage.** The Fleet sends a ship to see how he does it. The visit goes badly | -28 | a report of six lines, one collapsed gallery, wounded in the bunk room; the stores terminal is still there |
| **4 Takeover by force.** UC marines | 0 | marines' standing order, a clerk's inventory: "one laboratory certificate, framed, evidence". The captain's order is gone, his last receipts lie behind a drawer. No pirates speak any more: they are dead |
| **5 Repair.** The crew opens the gallery | +20 | work order, scaffolding, and a foreman's log about the drill they found, plastic still on the seat. They have asked for a buyer. Somebody has pinned the lab sheet to the work plan |

The sheet of paper goes through every chapter and fools almost everybody. Each chapter can be understood alone, and a player who knew chapter 2 gets more out of chapter 5.

## 7. Verification rules

Rules run in two places. **Offline** they judge every pack before it can ship. **In the core** they judge every finished site, in the same code that the viewer and the verifier use (plan section 6). A site that fails gets the next story, then a vignette, then traces only.

"Tested" means that my prototype has the rule and that planted faults prove it works. The others are specified here and still have to be built.

### 7.1 One site, one moment

| Rule | Says | Where | If it fails | |
|---|---|---|---|---|
| **ST1 Reachable** | every document that the story needs can be reached without the thing it unlocks; none is only in a secret room | core, on the key-and-gate graph | other room, else other story | tested |
| **ST2 Reveal order** | what is marked forced or passed is really forced or passed; set-up before answer | core | other room, else other story | |
| **ST3 Knowledge** | nobody writes after their death or about what they cannot know yet | offline | pack rejected | tested |
| **ST4 No corpse among the living** | where people live or pass, no body, unless the body is part of the present chapter, at most a day old, and somebody reacts | core | body becomes a stain or moves behind a closed door | tested |
| **ST5 Every body has a reason** | an event, a name or a description, and at least one text or trace that explains it | both | body removed | tested (as CH7) |
| **ST6 The present is true** | a text in the present tense matches holder, condition, time of day, number of people | core | variant, else text left out | holder and condition tested (as CH2) |
| **ST7 The key hint is true** | the hint names the room class and hiding place where the key really is | core | other variant, else no hint | |
| **ST8 Dates** | each date lies inside its chapter; nothing is shown before its day (6.7) | both | offline: pack rejected; core: the text waits for its day | tested (dates as CH1) |
| **ST9 Amount** | one document per slot, at most 3 per room, not more than the size allows | core | lowest priority is left out | built, no planted fault yet |
| **ST10 Voice** | group style numbers inside their range, no blocked names, no unexplained speaker | offline | text rewritten | style numbers built |
| **ST11 Story distance** | see 7.3 | both | other story | |
| **ST12 Closed room** | not on the main line, holds no needed key, nobody lives there, closing it cuts nothing else off; the player can open it or look in | core | stays open, story without it | tested, except the way in |
| **ST13 Lore** | L1 to L9 in 3.6 | offline | pack rejected | |
| **ST14 A reward** | understanding the story gives the player at least one thing | offline | pack rejected | |
| **ST15 Stands alone** | each document names its people and place well enough to make sense when found first | offline: a reader model without the other texts answers "who, where, what is wrong" | text rewritten | |
| **ST16 Somebody knows** | where people live on an older story, at least one text, habit or conversation refers to it | core | behaviour or note from the holder's set is added | |

ST15 and ST16 answer two weaknesses of vanilla: numbered notes found out of order, and occupants who have not noticed the past.

### 7.2 Over time

| Rule | Says | |
|---|---|---|
| **CH1 Order** | chapters in order; every text and trace dated inside its own chapter | tested |
| **CH2 The present is the newest chapter** | live texts, people and work belong to the present holder and condition | tested |
| **CH3 The dead stay dead** | the people rule, 6.4 | tested |
| **CH4 Gone is gone** | what was sold, buried or taken cannot stand there later | |
| **CH5 Rooms** | nobody and nothing new in a room that has collapsed or is closed; a collapse never cuts off the goal | tested |
| **CH6 Fading** | amounts per layer, 6.3 | built, no planted fault yet |
| **CH7 No loose ends** | a text that points to a thing, person or text is removed or changed when its target fades | tested |
| **CH8 Distance over the whole history** | 7.3, with the chapters' traits | |
| **CH9 Taken is taken** | what the player carried off never comes back | |
| **PZ1 to PZ6** | the peace rule, 6.5 | PZ1 to PZ5 tested |

Every rule needs a test that breaks it on purpose, and the checker must find each fault by the rule that was meant for it. My prototype does that for 25 kinds of fault.

### 7.3 Story distance

V9 asks whether two buildings are too similar. The same is needed for stories, and it must not look at the words. A study of 2025 (Xu and others, arXiv, read) shows that language models repeat **plots** while the wording looks fresh, and that word measures miss most of it. So each story carries traits and is compared by them:

| Trait | Weight |
|---|---|
| archetype and second archetype | 25 |
| cause | 15 |
| signature object and trace sets | 15 |
| who the people are to each other | 10 |
| how it ends | 10 |
| how it is revealed | 10 |
| order of the beats | 10 |
| kind of reward | 5 |

- **In the library:** any two stories at least 50% apart. A reader model also compares the summaries of the nearest neighbours: "is this the same story?"
- **In a save:** never the same story twice until all fitting ones are used. No same archetype and cause on the same planet or among the last 20 sites. No same signature trace among the last 20. The average distance to the last 200 sites is reported, like V9.
- **The weights are my first guess**, to be set with marth's marks (plan section 8).

**How many stories are needed** (TEST, `capacity.py`: simulated saves that draw under these rules):

| Stories in the library | First repeat after about |
|---|---|
| 40 | 31 story sites |
| 120 | 101 |
| 300 | 256 |
| 600 | more than 400 |

## 8. Where the sentences come from

> **8.1, 8.2 and 8.4 are replaced by R1 and R5.** The originality gate (8.3) and disclosure (8.5) still apply, now to single units.

### 8.1 The options, ranked by quality and stability

Efforts are my estimates (INFERRED).

| # | Option | Quality | Variety | Effort | Size | Translation | Risks | Lite |
|---|---|---|---|---|---|---|---|---|
| **1** | **Offline library, written by AI in a controlled "writers' room", checked by machine, the best 20 to 30 stories finished by marth or volunteers** | Highest that this project can reach in volume | as 2 | as 2, plus evenings of human time | as 2 | as 2 | human time | yes |
| **2** | **The same library without the human finish**, marth reads samples only. Whole texts, fixed names | High. The aim is to pass vanilla's median; the blind jury measures it (8.2) | 300 stories, each with several holders and chapters | 6 million output tokens for 300 stories: 12 hours of writing in sequence, 3 with four writers in parallel. Checks and reviews about the same again | about 8 MB | normal string files | sameness of plots (7.3 answers it), disclosure duty (8.5) | yes, the same file |
| **3** | **Hybrid: whole texts plus a few slots** (number of guards, room, planet name, weather) | High while the slots stay few | a little more than 2 | as 2, plus one engine hook or alias text (9.2) | as 2 | slots break grammar in some languages | wrong grammar, stale values in the inventory | yes |
| **4** | **Community packs**: a public format and the same checker | mixed, the best ones very high | grows | about 60,000 tokens (7 minutes) for format and documentation, then review of each pack | small | each author's | originality and tone of strangers' texts | yes |
| **5** | **Library written only by humans** | High | small for a long time | about 1,100 finished words per story, all by volunteers in their free time | small | as 2 | 40 stories already repeat after about 31 sites (7.3) | yes |
| **6** | **Run-time grammar of written fragments** | Low to medium. Vanilla does this on its generic derelict terminals, and it shows | many combinations, few stories | about 2 million tokens (4 hours) for a good one | under 1 MB | very hard | technically different, felt the same | yes |
| **7** | **Language model on the player's computer at run time** | uneven, unchecked | endless | large, unknown | 1 to 3 GB | no | wrong facts, breaks "same seed, same site", cannot be reviewed, needs a strong computer | no |

**Recommendation: build 2, and grow it into 1.** Use 3 only where a number is the whole point: whiteboards, stores lists, guard counts. Vanilla letters can show those without any text record (4.6). Add 4 after the first release. Use 6 for nothing that the player reads as a story.

Two sources support this. Bruno Dias, who built such systems for games, wrote that a grammar gives "200% as much content with 400% as much work" (WEB, helper). Cook reports that players of his generated station worked on the puzzle, but nobody retold its story (WEB, read). A library avoids both: every sentence is finished, read and tested before it ships.

### 8.2 The writers' room

The plot comes from our own sampler, not from a language model, because models left alone invent the same few plots (7.3).

1. **Skeleton.** Program: archetype, cause, roles, ending, reveal, beats, trace sets. Drawn with weights from section 2, distance checked against the library.
2. **Story bible.** People, wants, secrets, 8 to 14 dated events, one object, the turn, the last line. Two rival drafts, a third model picks.
3. **Documents, one at a time.** A fresh call for each writer in the story. It gets only what this person knows on that day, the reader the text is meant for, the style card of the group and the length. **This is the most important step.** It creates the misunderstandings, half-truths and different voices of the best vanilla stories, and it stops everybody from knowing the plot.
4. **Later chapters.** For each likely holder: what do *they* make of what is left?
5. **Fact check.** A model lists every fact in every text; a program compares them with the event list: who, when, where, alive or dead, what was known.
6. **Style check.** Numbers per text (3.2), a list of worn-out phrases, no moral at the end, no text that explains itself.
7. **Lore check.** L1 to L9.
8. **Originality gate.** 8.3.
9. **Blind jury.** Three models see new and vanilla texts mixed, without labels. Which is better written? Which one did a machine write? Who is speaking? A pack passes when it is at least as good as the vanilla median. Weak texts go back to step 3, at most twice.
10. **marth reads** a sample, and everything that the jury disagreed about.
11. **Compile** into records, prop sets and rules.

Rules that came out of my own blind test (10.4) and belong in steps 3 and 6: at most every third text may end on a punch line; no text explains its writer's character or its own irony; one loose end per story stays on purpose; every writer has a form of their own (one lists, one reports, one rambles); after every polish the fact check runs again.

Cost per story: about 20,000 output tokens (2.5 minutes of writing), including rejected drafts.

### 8.3 The originality gate

Nothing from any Bethesda game may ship. The gate compares every new text with all 6.63 million words of the six games, spoken lines included. The limits come from measuring how much Starfield itself overlaps with the older games, so they allow normal English and nothing more:

| Measure | Starfield against the older games: median, 95th percentile | Limit for our texts |
|---|---|---|
| Longest common run of words | 95% of texts share no run of 8 words | 7 words or fewer; a run of 7 only if it is on a list of everyday phrases |
| Share of 5-word runs that occur elsewhere | 1.5%, 7.7% | 7.7% |
| Share of 6-word runs | 0%, 2.9% | 2.9% |
| Names | | none that a person in the games has |
| Plot | | a reader model compares with the summaries of all coded vanilla stories: people, object and turn must not all match |

Word overlap alone is not enough: a story can copy an idea without copying a sentence. Hence the last row. The writer models never see game text, only the style card with numbers and rules. My samples pass the word and name tests; the longest run that they share with any game text is 6 words, everyday phrases such as "I had nothing to do with".

### 8.4 Size and translation

300 stories are about 4,800 texts and 340,000 words: 2 MB of strings and 4 to 6 MB of records in the plugin, calculated from vanilla's record sizes (9.1). Each further language adds about 2 to 3 MB. Because no sentence is built at run time, translators can work with normal string files. Lite uses the same library, and its certified seeds can fix a story number offline.

### 8.5 Disclosure

- **Nexus Mods** requires that AI-made content is declared; a mod whose text is mostly made by AI needs the tag "AI-Generated Content". All mods must comply by 2 January 2027 (WEB, article 180 as updated on 29 November 2026). The same tag covers code that was mostly written by AI, so this mod probably needs it with or without these stories (INFERRED).
- **Bethesda Creations**: a press statement of 2023 excludes generative AI. For free Creations I found no clear rule (WEB). Ask before uploading there. The Creation Kit licence also wants a fixed line in every mod that says ZeniMax did not make it (WEB).
- **What to expect.** In a study with 154 people nobody could reliably tell generated game levels from hand-made ones, but levels that people *believed* to be generated got 2.92 for fun instead of 3.72 (Bazzaz and Cooper, CHI 2026, WEB, helper). Declaring it is still right, and required. Honest wording helps: what AI made, what was checked, what marth wrote and chose. Decision S6.

## 9. How the game shows text, and what we can hook

Read from `Starfield.exe` 1.16.244.0 (READ; relative address and address-library id, all checked again for this report) and from the plugin records (DATA).

### 9.1 Text in records

| | |
|---|---|
| Slates, notes, audio logs | one `BOOK` record each: 1,368 in the game and its official add-ons. A display type decides the look: 0 paper (418), 1 slate (762), 2 (one record), 3 audio (187). Two optional header lines. An audio log names a scene that plays the voices; 109 of them also carry a text |
| Terminals | `TERM` (501) opens one or more menu records `TMLM` (974). One menu record holds several texts: an introduction and one per menu item. An item can also open a slate |
| Text on placed objects | none: 0 of 1,328 placed terminals and 0 of 1,796 placed books carry a text of their own. **In vanilla, one text means one record** |
| Record sizes in `Starfield.esm` | book 868 bytes on average, terminal 1,117, terminal menu 476 |

### 9.2 Can text be set at run time?

Yes, in two ways besides vanilla's own (A):

| Route | How | Fact | Judgement |
|---|---|---|---|
| **A. Own records** | each finished text is its own `BOOK` record or `TMLM` entry in our plugin | how vanilla works | **Recommended.** Nothing to break, translators' tools work, a slate in the inventory stays right for ever, works without our DLL. Costs a few MB |
| **B. Placeholders in a text** | `<Token.Name=...>`, `<Token.Value=...>`, `<Alias.CurrentName=...>` in the record, values attached to the placed object | Confirmed: opening a placed slate (0xA82210, id 61281) passes the object's own replacement data to the menu, which applies it to title and text (0x15E33D6 and 0x15E343D call 0x54E640, id 45598). Vanilla uses placeholders on five generic derelict terminals (`SE_DerelictTextReplacementScript`) with random numbers, names and lines | Good for numbers and names. Whether the values survive in the save and in the inventory is open (9.4); vanilla's script fills them again at each opening |
| **C. One hook for everything** | our DLL supplies the text when the menu asks for it | Slates: the fill function 0x15E3270 (id 91534) fetches the text at 0x15E33B0 through 0x5DBB20 (id 47352). Paper books do the same in 0x1E9DCF0 (id 113534) at 0x1E9DDBE. Terminals: every text passes 0x16F8A70 (id 95326), and the terminal in use is at 0x5F36C60 (id 921078) | Possible and small: two or three hook points. Needed only if texts are made at run time or come from files without a plugin. A slate in the inventory must then carry its text number |

> **Replaced by R5:** unique texts need route C with a pool of empty records.

**First version's recommendation: A for all stories, B only for numbers.** Keep C in reserve; the points are recorded here.

**Which kind of plugin.** A small plugin has room for 4,096 records, a medium one for 65,536. 300 stories need about 4,000 to 5,500 records (slates, terminals, menus), so the library goes into its own **medium** plugin, `LivingStarfieldStories.esm`. This also keeps texts out of the main plugin, so translations and story updates come separately.

### 9.3 What vanilla has already built and never finished

- **LocStory** (DATA): five story templates (mystery, reserved room, eavesdropping, artifact, shipwreck) with markers in 17 or 18 sites, driven only by debug quests. It looks like Bethesda planned something like this section and stopped (INFERRED). Our sites do not contain those markers, so nothing should collide.
- **Notes by cause of death on derelict ships** (DATA): five leveled notes for each of eight causes, ten for locked containers and 46 general ones. This is vanilla's own small story generator.
- **Generic lore terminals** (DATA): an abandoned test script that picks entries from a list.

### 9.4 Still open: probes

None of these blocks route A.

| Probe | Question | How |
|---|---|---|
| SP1 | Do replacement values on a placed slate survive save and load, and picking up? (I looked for a save routine in the data's own class and found none, so this needs the game) | small test plugin, one slate, read before and after |
| SP2 | Does a menu show the new text when the site's chapter changes while the save is loaded? | same plugin, swap the object |
| SP3 | A scene without voice files: does it show its lines, and for how long? | one scene, no recordings |
| SP4 | Loading time with 5,500 more records | measure the start twice, with and without |
| SP5 | Words spelled with letter objects and whiteboard letters: spacing, draw cost of 30 letters | one test room |
| SP6 | Does an activity marker accept our occupants when the module spawns them? | one test room, L1 of section 5 |

SP1 to SP6 fit into one test cell and one run of the automatic test rig, together with other probes of the plan.

## 10. Prototype plan

> **The library, step B and the five fixed kinds of story are replaced by the prototype in R6.** The checks and the review sheet still apply.

### 10.1 First offline build (no game needed)

Goal: marth can read, walk through and judge stories in the viewer before a single module stands in the game. Work is my estimate in output tokens and the writing time that follows from them.

| Step | Result | Work |
|---|---|---|
| **A. Core** | the Python model becomes part of the C++ generator core: packs, placing, chapters, checks ST, CH and PZ, planted-fault tests, same output on Linux and Windows | 150,000 tokens (18 minutes), then review rounds |
| **B. Library of 40 stories** | writers' room as scripts; 40 packs for small industrial outposts, each with texts for 3 or 4 likely holders | 800,000 tokens (1.6 hours), jury and fixes about the same again |
| **C. Compiler and trace groups** | packs to records, letters and prop sets in a test plugin; the first 60 trace groups (4.6) | 130,000 tokens (16 minutes) |
| **D. Review sheet** | per site: floor plan in walking order, texts at their places, props, a slider for chapters, checks | 60,000 tokens (7 minutes), as a page in the viewer |

First content for the G0 outpost: **five kinds of story**, chosen because they need few special rooms and no bodies among the living.

| Kind | Example idea | Needs |
|---|---|---|
| Fraud that outlives its authors | "Nine Percent" (sample) | office, pit |
| A lie to keep people out | the crew is told that Store 3 is infected; it holds somebody's stolen goods | closed side room |
| Debt | one of the crew has sold the air for next month | tank room |
| The machine that kept working | a robot still lays the table for a crew that left five years ago | mess |
| Two sides of one fight | a strike, told by the foreman and by the cook who hid its leader | bunk room |

### 10.2 Checks it must pass

1. 10,000 sites with 1 to 8 chapters: 0 rule breaks, and every kind of planted fault found.
2. Same seed, same site on both platforms, byte by byte.
3. Every text passes the originality gate.
4. Blind jury: the median is at least as high as vanilla's for the same kind and length, **and the texts are not called machine-made more often than chance**. My samples fail the second half today (10.4).
5. No two of the 40 stories closer than 50% distance.
6. marth reads 10 review sheets and marks them like the layouts (`review/labels.jsonl`). That is about 8,000 words, roughly 40 minutes of reading.

### 10.3 Example: what the prototype prints today

One generated outpost with my sample story, two chapters (founded by the company, later taken by the Crimson Fleet). Room classes, keys, gates and the walking order come from the model, not from my hand.

| Step | Room | People now | What is there |
|---|---|---|---|
| 0 | airlock | | |
| 1 | shaft | | |
| 2 | core storage | | **past:** slate "Not for the File"; a spoon on the tool board, a crate with a Cydonia label |
| 2, side | supervisor's office | crew | **past:** terminal "Incident Report (Don't Send)" |
| 3 | stores office | crew | **now:** terminal "Stores, Week Six" |
| 3, side | storage | crew | **key** for the gate |
| gate | | | |
| 4 | mess | crew | **now:** slate "To Everybody With an Opinion"; the Fleet's sign over the old one |
| 4, side | pit | crew | **past:** audio log "Drill Unit 1 - Cab Recorder" |
| 4, secret | closet | | |
| 5 | pit, boss | crew | |
| 5, side | storage | crew | |

Checks: all passed. Every player passes five of these rooms before the boss. The sheet also shows what is still rough: the model has no drill cab, so the audio log lies in a side pit where people work, and the secret closet is empty. Real modules with named slots solve the first; rule 5 in 4.5 (a last page in the secret room) asks for the second.

### 10.4 What the blind test says about my samples

Two rounds, five AI judges who did not know which texts were mine. All vanilla texts were drawn at random, except one benchmark.

| | My texts | Vanilla |
|---|---|---|
| **Round 1:** single texts, three judges. My five against ten Starfield texts of the same kinds and lengths | mean 7.8, 8.4 and 8.0 of 10 | mean 4.3, 4.1 and 4.2 |
| Guessed to be machine-made | **15 of 15** | 0 of 30 |
| **Round 2:** whole stories, two judges. My revised story against four Starfield places with a similar amount of text | 8 and 9, first place twice | 3 to 7, mean 4.6 |
| Benchmark: the derelict `SE_KT08`, one of vanilla's best | | 6 and 7 |
| Named as the most machine-like | faintly, by both | one vanilla log, by one judge |

**What I take from it**

- The approach can reach and pass vanilla's quality for small places.
- It gives itself away by being too tidy: every sum works out, every detail pays off, every text closes on a neat last line, and writers explain themselves. After removing the worst cases the second round called it "faint" or "none clearly". The rules in 8.2 come from here.
- Both judges of round 2 found a contradiction (a geologist who knows the ore is worthless and later says she believed in it). **I had put it there while polishing.** It is fixed, and it is the reason why the fact check must run after every change.

**How far to trust it.** Not very far. AI judges may prefer AI writing. The judges could see the project's name in their surroundings. My five texts support each other, single vanilla texts stood without their place, and in one vanilla story an audio log had some lines in the wrong order through my extraction error (1.3). marth's own reading is the test that counts. After round 2 I changed four of the five texts again; that last version has not been judged.

### 10.5 Order in the project

| When | Story work |
|---|---|
| now, with the generator core | step A, because rooms and stories are chosen together |
| before the module kit is built | slots for documents, whiteboards, letters and activity markers in every module; one closable side room |
| with the first playable outpost | 40 stories, L0 and L1, probes SP1 to SP6 |
| first public version | 300 stories, L2, some L3 |
| with the war simulation | chapters from real events, L4 one type at a time |

## 11. Decisions for marth

> **S1, S2, S4, S11, S12 and S13 are replaced by the table in R6.** S3, S5 to S10 and S14 stand. (These S numbers are decisions, not the scoring terms of the plan.)

**Needed before the prototype**

| | Question | My recommendation |
|---|---|---|
| **S1** | Who writes the sentences? (8.1) | An offline library by AI in a controlled writers' room, sampled by marth. Later the best 20 to 30 stories are finished by hand |
| **S2** | How much story per place? (4.4) | Outposts: 60% a full story, 25% a vignette, 15% traces only. More in larger places |
| **S3** | How deep does the living side go? (5.3) | L0 and L1 at once, L2 with the first public version, L3 for the best stories, L4 event by event with the war simulation |
| **S4** | May the layout keep room classes open until the story is chosen, and give every site of 10 or more rooms one side room that can be shut (4.4)? What lies in there survives a takeover, as the only exception to your clean-up rule (5.1) | Yes. With fixed rooms only 4 of 10 small sites got a story in my test, with this change nearly all |
| **S5** | Limits of content | No dead or hurt children shown (their drawings and letters may appear), no sexual violence, suicide only hinted at and never with a method, no real-world groups. Humour in about every third story |

**Can wait, with a working default**

| | Question | My recommendation |
|---|---|---|
| **S6** | Public statement about AI texts (8.5) | Declare it openly on Nexus with the tag. Ask Bethesda before any upload to Creations |
| **S7** | Do later chapters react to how the player acted? (6.8) | Yes, three variants of one line |
| **S8** | Voices for audio logs and talks (5.3) | Written transcripts first, volunteers later, machine voices only for robots and loudspeakers |
| **S9** | Numbers of the people rule (6.4) | The table as it stands; at most 5% of takeovers leave one survivor |
| **S10** | May evacuated civilians come home alive, by name? (6.5) | Yes. It is the only case in which named people return |
| **S11** | Library size | 40 for the first playable outpost, 300 for the first public version |
| **S12** | Where the texts live (9.2) | Own records in their own medium plugin, no hook |
| **S13** | How much marth reads | 10 review sheets for the prototype (about 40 minutes), later 5% of the library and everything the jury disagrees on (about 80 minutes for 300 stories) |
| **S14** | Numbers of the peace rule (6.5) | 60 days, 65% evacuated and 35% protected, raids 6% of incidents, massacres at most 2% of civilian stories and only in the past |

## 12. Risks and open questions

| Risk | What I do about it |
|---|---|
| **The texts sound machine-made.** The blind test says so, and players notice such things | rules from 10.4, a jury question for it, marth's ear as the last judge |
| **AI judges like AI texts.** Both my coding and my jury are AI | marth's marks on the first 10 sheets decide how much the jury may be trusted; use a jury from different model families |
| **Sameness after 100 hours** | distance rules, 300 stories, new packs with updates |
| **A story contradicts a quest or another mod at the same place** | our sites are new places; no vanilla names or persons in packs except known institutions |
| **Players do not notice the layers** | every story must work in a single visit; chapters are a bonus |
| **Real rooms offer fewer places than my model assumes** | slot counts are part of each module's acceptance test |
| **The save grows** | 44 to 114 bytes per site; measure again with the plan's timing test |

Not answered by this research: how staging looks (poses were counted, not seen), how much players read in generated sites, and how the pieces of 5.3 L3 and L4 behave in the game.

## 13. Sources

Local material: `_local/research-tools/story-opus/` (private, never to be published): `corpus/`, `coding/` (codebook and all codings), `tools/`, `proto/` (the model and its tests), `out/` (raw results, `engine.txt`, `web-craft.txt` with 110 graded sources).

Web sources used in this report. "Read" = I read the source or the cited part myself; "helper" = read by a research helper.

- Cook, *Generative Forensics*, IEEE CoG 2020, arXiv 2004.01768 (read)
- Xu and others, *Echoes in AI*, 2025, arXiv 2501.00273 (read in part)
- Smith Nicholls and Cook, *That Darned Sandstorm*, FDG 2023, arXiv 2304.08293 (helper)
- Kreminski and others, *Cozy Mystery Construction Kit*, FDG 2019 (helper)
- Bazzaz and Cooper, *Playing the Imitation Game*, CHI 2026, arXiv 2602.14254 (helper)
- Ruskin, dynamic dialogue, GDC 2012 slides (helper)
- Dias on Improv and Voyageur, sub-Q, 8 May 2018 (helper)
- Justin Alexander, *Three Clue Rule*, 2008 (helper)
- Smith and Worch, *What Happened Here?*, GDC 2010 (helper)
- Burgess and others on Bethesda's level design, 2008 to 2014, blog.joelburgess.com (helper)
- Fenstermaker on Vault 11, Eurogamer (helper)
- Nexus Mods, article 180, AI policy, updated 29 November 2026 (helper)
- PCGamesN, 6 December 2023, on Creations and generative AI (helper)

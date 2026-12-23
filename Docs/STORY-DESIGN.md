# Living Starfield: story design for generated sites

Merged design, 22 December 2026, written by a Claude Fable 5.2 agent from two parallel research runs:

- **Run A:** `Docs/RESEARCH-STORY.md` (Fable 5.2). Its section 8 overrides its sections 0 to 7.
- **Run B:** `Docs/RESEARCH-STORY-OPUS.md` (Opus 5.6). Its section R overrides the rest.
- Example stories: `_local/story-examples/A/` and `B/`. Both runs stay on disk as the reference for corpus numbers, the voice guide and the full tables. This document is the design to build from; where it differs from either run, this document counts.

**Nothing here is built into the mod.** No generator output exists yet. The example stories were worded by hand under the method's rules.

**marth's rulings this design is bound by** (2026-12-22):

| Ruling | Where it is applied |
|---|---|
| No pre-written stories. A story emerges from the site's simulated event history. Offline writing supplies building blocks, never plots or casts | 1, 3, 4 |
| The story fits the site's current living state | 9 |
| Chapters open when the holder or the condition changes; older ones fade | 8 |
| Losers of a site are most likely dead. On recapture by the same faction, people who knew them can appear. Relatives are rare in militant factions, commoner among civilians | 8.3 |
| Civilians follow peace: protected or evacuated, raids rare and answered (`DESIGN.md` Phase 5a) | 9.3 |
| First chapter: the layout leads, the story occasionally asks for a feature | 7 |
| Every room has a real purpose; combat is an encounter layer, not a room type | 3.3, 3.4 |
| Layouts make sense as buildings; no conjured features | 7.2 |
| A new holder clears the bodies | 9.1 |
| Blind test: A's examples "much better than B", "probably passable as is". Lean on A's method and voice | whole document |
| Three AI tells become gates in the text pipeline | 6 |
| Story writing goes to Fable; every review is by Opus | 14 |

**Marks used:** DATA = measured in game files. READ = read in the game's program. CODED = judged by AI readers with a rubric. TEST = run in an offline model. Unmarked statements in sections 1 to 12 are design.

---

## 1. The method in one page

1. **Event log.** Every generated site has a log of typed events. Each event has a day, the people involved, a room, the earlier events that caused it, and who can know of it. Sources: the world (what is given when the site is first generated), the war layer (holders, attacks, raids, responders, supply, condition), the site's own life rules, and the player's acts.
2. **Life rules.** Between war events a small rule set runs on the site's people and on a few pressures that the world state sets. A rule has a condition and an integer roll, and produces an event with its causes.
3. **Planner.** It reads the log and decides what is worth telling, who would have written it down, in what form, for whom, and where it would lie. It also decides what each event left in a room. It applies craft rules; a log that cannot meet them gets fewer texts, not padding.
4. **Text assembly.** A document is a frame and one **move** for each event it tells. A move is one to three sentences written offline for one event type, from one point of view, in one voice, with conditions on the event's facts and slots for names, numbers and things. The bank holds no sequence of events and no person.
5. **Gates and checks.** Three tell gates and an originality gate on text; machine checks on reach, order, living state, time, knowledge and world rules; a separate checker with planted faults; marth's blind reads.

"Never a plot" as a testable rule: a move may state only what its conditions and slots give it, and the bank contains no ordered list of events.

**The main risk, stated plainly.** Both runs agree that it is not yet shown that assembled text reads as well as hand-written text. A's two examples show what the method aims at; they are not evidence of what a bank produces on average. The first text-bank build (section 14) exists to answer this before anything else is built on it.

---

## 2. Event log and site record

### 2.1 Records and their cost

All sizes are sums of field sizes, not measurements. They must be measured with the layout plan's timing test before the co-save format is fixed.

| Record | Fields | Size |
|---|---|---|
| **Snapshot** at first generation | Holder, builder, condition, zone status then and now, protector, planet facts, layout features used as anchors, rules version, number of tries | about 32 bytes |
| **Person** | Name seed (4); role, want, two traits, fate (5); two ties: person and kind (3); a habit and an object of their own (2) | 14 bytes |
| **Event** | Type (1); source and visibility (1); game day, negative before the campaign (4); actor and target as cast indices (2); room (1); two cause links (2); two values: a count, an outcome, a thing from the vocabulary of 6.1 (4); flags (1) | 16 bytes |
| **Document plan** | Writer, intended reader, form, purpose, day, room and slot (8); then move id and variant per move (3 each, 3 to 6 moves) | 17 to 26 bytes |
| **Trace binding** | What, room and slot, state, the event it belongs to | 6 bytes |
| **Chapter mark** | Kind, holder, outcome, day, link to the previous mark (chain hash) | 12 bytes |

| Where | What | Size |
|---|---|---|
| Campaign side file `stories.lsl`, append-only | Per generated site at first generation: snapshot, 8 to 16 people, 20 to 30 events, 3 to 8 document plans, about 11 trace bindings, 1 to 3 chapter marks | about 0.8 to 1.0 KB a site; 2,000 generated sites: about 2 MB |
| Same file, later | 16 bytes for each later event; new document plans and bindings when a chapter is shown | small |
| Each save, beside `SITS` | Head of the site's log (chain hash, 4); game time up to which each part was brought up to date (4); play facts: named kills, boss kill, captive freed, seals and secrets opened, documents taken (5 to 7) | 13 to 15 bytes a site; 2,000 sites: about 30 KB |
| Sites never generated | Only the war layer's own facts. No story data | 0 |

- **No text is stored anywhere.** A document is rebuilt from its plan and the installed bank when it is shown.
- **The plan is stored, not re-derived.** After an update of the bank or the rules, a site the player knows shows the same texts. Move ids are never reused; a retired move stays in the bank.
- **Life events are stored once rolled.** A later version of the rules never rewrites a site's past.
- Saves of one campaign can diverge, so the log is keyed by site identity and chain hash, as in A 4.14.

Sources: A 8.3 and 4.14 (records, side file, chain hash); B R4 and 6.6 (document and trace sizes, the time up to which a part was filled in, the "taken" bits).

### 2.2 Visibility and knowledge

Tell gate 2 (section 6.2) needs to know who knows what on a given day. This is computed from the log, not stored per person.

- Every event has a **visibility**: open (everyone on the site that day knows), participants only, or secret (the actor alone, or actor and target).
- Knowledge passes only through events: told, wrote, read, found, overheard, witnessed. These are ordinary events in the log.
- **Common ground** is what everyone living at the site knows without an event: who lives there, the routines, the rooms, the head count, anything open.
- A **belief** is an event of its own type that points at the event it is about and may be false. This is how "the new commander is wrong about the closet" is represented (A's story 1, events 11 and 26).

The planner can therefore ask, for any person and day: does this person know this fact, believe something else, or know nothing?

### 2.3 What the war layer and play state must supply

| From | Per site |
|---|---|
| War layer | Founding (builder, day, zone status then); zone status changes; protection begins and ends; evacuation; every attack and raid with attacker, outcome, losses on each side as counts, responder and response time; holder change and what the new holder wants the site for; supply state (relief or resupply overdue); condition and damage changes with their cause; repair steps |
| War layer, supply | Everything `WAR-DESIGN.md` section 4 emits (supply changes with cause, shipments late or missed, rationing, gear downgrades, sieges, reinforcements that never came), and any further war truths it adds. Read the current `WAR-DESIGN.md` when the finaliser runs |
| Play state | Kills of named people, the boss kill, a captive freed, seals, secrets and gates opened, documents taken, whether the last assault was silent or open |

---

## 3. Life rules and the planner

### 3.1 Life rules

People have a role, a want, two traits, ties to each other, a habit and an object. Pressures come from the world state: supply, danger, environment, wear, boredom, secrets. Rules are data, per kind of holder. Examples from A's two worked stories:

- A bored garrison adopts something.
- Refused help, a sergeant tightens the watch.
- When a post falls, the defenders fall back to the deepest dead end, and whoever holds the site's asset denies it to the enemy.
- An inherited living thing is kept if one newcomer has the trait for it.
- A secret that two people share and never speak of is written down by each, separately.
- A protector and a household produce one friction and one bond.

Rules taken from B (R1, R2):

- Results are real. If a captain sold the rifles, the racks are empty and the count is short (decision SD8).
- A person's habit and object appear in what they write and as props where they lived.
- Letters, people and goods move between sites only with a ship or a courier. B's life model let them move without one; that needs a rule before the port.

**Physical validity starts here, not in the text.** A fault, repair, wound or weapon event takes its thing and its outcome from the vocabulary of 6.1. An event that the vocabulary does not allow cannot be rolled, so no text ever has to describe one.

**How much is simulated (decision SD7).** Life events for a period are rolled when the site is next brought up to date, from the war layer's real events for that period, then stored. Nothing runs while the player is elsewhere.

### 3.2 What the planner recognises

The story kinds of A 4.6 and B 2.2 are no longer things to choose. They are **patterns the planner looks for** in a log: a hidden act with consequences, a wrong suspect, a promise built on an error, a warning ignored, a garrison that waited, a new holder misreading what it found, a return. The weights by holder kind in A 4.6 become weights of the life rules.

### 3.3 Document rules

A document exists only if a rule gives it all of these. A document without one of them is not written.

| Field | Question | Examples |
|---|---|---|
| Writer | Who would write this event down? | A commander keeps the post log. A sergeant pins a roster. A repair chief keeps a work list. A child writes where she hides |
| State | What state is the writer in after what happened to them? | Calm, strained, afraid, grieving, bored, proud. It picks the variant |
| Intended reader | Who is this written to? | Self, a named person, a successor, command, the crew, "whoever opens this" |
| Purpose | Why write it at all? | Duty record, order, request, warning, confession, keeping count, mourning, a joke for the crew |
| Occasion | Why now? | The event that made them write |
| Place | Where would the writer or the reader have left it? | On the terminal it was typed at. Pinned where the order had to be seen. In the locker. On the body. Where the finder keeps found papers |

The place comes from the room's **purpose** and its furnishing (marth's rulings): a log lies on the desk in the command room, a roster on the board in the mess, a private slate under a bunk pillow or at the back of a locker. Combat is a layer on top; a text in a room with an encounter sits off the fight line and is never the first sign of the story.

Carriers by holder follow vanilla's mix (A 4.9, DATA): UC, corporate and science holders lean to terminals; outlaws and settlers to slates and walls. A terminal stacks entries, each holder's above the last, so it is the site's memory.

### 3.4 Trace rules

A trace is what an event left in a room: who did what, with what, where, and what later people did about it.

- **Every trace has a cause in the log and an age.** Blood is fresh for a day and brown after a week. Body forms, blood and dust follow A's age table (4.8), checked against the planet.
- **It stands where it would be.** A cup needs a table. A body lies where the event put it.
- **Ordinary things stay ordinary.** Beds match the number of people, chairs match plates. Then the one thing out of place is a clue. (B 4.6.)
- **One trace per room carries the story.** The rest is furnishing by purpose, which the furnishing pass of G1 supplies.
- **Bodies are not posed.** A body has the posture its death gives it and the objects of its last event: the torch she used, the slate where she put it down. This replaces A's "tableau rule" and its target of 60% staged bodies (A 4.8, 2.10), which invited drama for its own sake. See tell gate 3.
- Trace groups are ours, built from vanilla base forms. Vanilla has no ready-made story scenes among its 15,117 prop groups (B 4.6, DATA). About 60 small groups for the prototype, each with the stance states of 9.2.
- **Wall writing** is spelled with the game's own letter objects (A 2.7, B 4.6, DATA): signs, spray letters, whiteboard characters. A whiteboard can show the real number of guards. Every sprayed word comes from a checked list. Needs probe P-S7.

**Slots.** A 4.8 asked the module library for twelve slot roles. With furnishing now extracted in G1, most of them belong to **furniture pieces** (desk top, bunk, locker interior, notice board, tool cart, shelf), each with its mount and use clearance. Only four stay with the architecture: a wall strip for writing, a door that can be sealed, a floor patch off the walk line, and a yard spot for graves. This must be agreed before modules and piece sheets are authored in number (decision SD15).

### 3.5 Craft rules

These are the findings on what vanilla's best site stories have (A 2.9, B 2.6, CODED), turned into requirements on the plan. The hand-made derelict ship encounters are the level to reach: mark 4.6 against 3.4 for other Starfield stories; four or more beats in 100% of them, a returning detail in 84%, a room that finishes the text in 89% (A 8.6).

| Id | Rule |
|---|---|
| CR1 | Four or more kinds of beat among the told events |
| CR2 | A thing, a number or a phrase shared by two events returns in a later text. The link is computed from the log, not written |
| CR3 | One writer believes what the log shows to be false, so the reader ends up knowing more than any writer alive |
| CR4 | One told event has its end shown only by a room |
| CR5 | A writer's state changes with what happened to them and picks the variant |
| CR6 | Cause and outcome of the central event can both be found. Each key event has two pieces of evidence, by different writers or of different kinds (text, object, behaviour) |
| CR7 | Each writer has a form of their own: one lists, one reports, one rambles |
| CR8 | Not too tidy. One loose end stays. No text explains its writer's character or its own irony. How many texts may end on a pointed last line is counted and reported, with a first cap of one in two (B proposed one in three from AI judges; marth's reads set the number, decision SD3) |

A log that cannot meet four of CR1 to CR6 is told as an anecdote (one or two texts and a trace) or as traces only. **How much story a site gets is decided by its log**, inside the caps of A 4.15 and the word budgets of A 4.7 rule R9 (outpost up to 600 words, facility 1,200, complex 2,000, ultra 3,000). Decision SD4.

### 3.6 Walking order

Taken from B 4.5, computed on A's walk graph with dominators (A 4.7). Distance from the entrance does not control the order in which players find things: in Starfield, numbered notes that belong together lie in reading order in 22 pairs and in the wrong order in 23 (B, DATA). A's own correction agrees: the corpus shows no law of placement (A 8.8). Only two things control order.

| Strength | Meaning | Used for |
|---|---|---|
| **Forced** | The document or its room holds the key or the knowledge that opens the next part | The turn, once per story at most |
| **Passed** | Its room lies on every possible way to the later room, gates included | Set-up before answer |
| **Near** | Only closer to the entrance | Mood, extra voices |

The core computes the rooms every player must pass: 3 to 5 before the boss room in outposts, 6 to 10 in facilities (B, TEST on synthetic room graphs; to be re-measured on real layouts). So three to five steps of a story can be guaranteed even in a small site. Everything else must make sense in any order.

| Id | Rule |
|---|---|
| WO1 | Result first: within the first third of the must-pass rooms the player sees something wrong and unexplained. The yard counts |
| WO2 | The first document gives a person, not an explanation |
| WO3 | No text answers a question before the walk has raised it: if room A is passed before room B, the text in A gives no more of the truth than the text in B |
| WO4 | **The turn** (the open reading) lies in a passed or forced room, at or after 70% of the must-pass rooms, never in a secret or sealed room |
| WO5 | **The deep reading** is one last page in the secret or sealed place. It changes how the story feels. Nobody needs it to understand the site |
| WO6 | Every document stands alone: it names its people and place well enough to make sense when found first |
| WO7 | A key hint lies on the near side of its gate and names a thing that really stands in the key room. The key can always be found without reading |
| WO8 | Understanding the story gives the player at least one thing: a key place, a stash, a warning, a name. Vanilla gives nothing at 37% of its story places (B 4.7, CODED) |

Both of A's examples already have this shape: the turn in the ops room and the kitchen, the deep reading behind the sealed door and in the storm cellar.

---

## 4. Text assembly

### 4.1 The move

| Field | Content |
|---|---|
| Id | Never reused |
| Event type and viewpoint | One event type, seen from one side: actor, target, witness, hearsay, finder. "I took it", "I was blamed for it", "I heard about it" are three moves (B R1) |
| Voice | Faction register and role class, from the style guide (A 3.3, B 3.2) |
| Writer state | CR5 |
| Form | Log entry, order line, letter line, list line, report line, exchange of a recording |
| Speech act | Inform, record, instruct, request, confess, mourn, joke, deflect, reassure oneself. Used by tell gate 2 |
| Conditions | On the event's facts and on the document's reader |
| Slots | Names, numbers, things, rooms; optionally a returning thing, number or phrase (CR2). Things and their verbs are filled from the vocabulary of 6.1, never written into the move as free text |
| Asserted facts | Which facts of the event the move states. Used by tell gate 2 and by the fact check |
| Ending | Plain or pointed (CR8) |

Rules:

- Whole sentences only. Moves join only at sentence boundaries. Vanilla's own fragment joins were marked 2 of 5 (A 6.3, CODED).
- The most exact unused move wins; ties are broken by the site's hash.
- **Repetition:** a variant once per site. For the turn and the deep reading, not within the 200 most recent sites. Three or more variants for every frequent event. A phrase that carries a story (a private joke, a refrain) is tracked like a move: A's two hand-written examples both lean on "I can count", which a reader of several sites would notice.
- Document templates with conditional sentences serve institutional forms (reports, notices, manifests). Fragments serve signs and labels only.
- Translation: one bank per language. Moves carry conditions for grammatical gender and number. English first.

### 4.2 Bank size

| | Size |
|---|---|
| Prototype: one site type, three kinds of holder | 600 moves (A) to 1,000 units (B). Decision SD2 |
| Release | Set by the coverage gate (10.3), not by a target. A's estimate: about 150 event types and 12 voices, 2,500 to 4,000 moves, about 0.5 MB a language. B's estimate: 10,000 to 15,000 units. Neither is a count |

### 4.3 How the bank is written

Offline, by Fable (marth's ruling), in A's voice. One event type and viewpoint at a time, with only what that writer knows, the reader the text is meant for, the style card and the length (B 8.2 step 3: a fresh call per writer is what creates misunderstandings and different voices). The writing model never sees game text. Every move then passes section 6 before it enters the bank, and the fact check runs again after every polish: B put a contradiction into its own sample while polishing (B 10.4).

---

## 5. Voice and lore

Unchanged from the two runs; not repeated here. The style guide by faction, the formats, the calendar and the list of what Starfield never does are in A section 3 and B section 3. The lore checks are merged as one list: A's L1 to L14 plus B's two additions: no instant contact between systems (news from elsewhere needs a ship, a courier or a delay), and plausible money and quantities (credits, crew size, days of air and food). In this document they are called LR1 to LR16, because A's L, R, D, T and W labels collide with `PLAN-PROCGEN.md`.

---

## 6. The tell gates

marth's three AI tells, as gates. A move or a document that fails gate 1 or 2 does not ship. Gate 3 needs judgement and is calibrated against marth.

### 6.1 Gate TG1: technical and physical accuracy

marth's example: a bearing reduces friction and cannot be cut. A belt can be cut, but a cut belt is replaced, not refitted.

**A vocabulary of things**, built offline and reviewed, is the single source for every fault, repair, wound and weapon detail:

| Domain | An entry holds |
|---|---|
| Parts and machines | What it does; what it is made of; how it fails (the verbs that are true of it: seizes, wears, cracks, burns out, is cut, is pulled); how each failure is put right (replace, refit, patch, rewind, realign), with what tool and what spare; whether one person can remove it by hand, and in how long; what it is worth; what stops working without it |
| Medical | Wound by cause and place; what it stops the person doing, and for how long; first aid and treatment; what is left afterwards (bandages, a limp, a scar) |
| Weapons and tools | What it fires or does; the marks it leaves; what it can cut, burn or breach, and what it cannot |
| Ship and site systems | Air, power, pressure, landing, comms: what each needs, how it fails, what a crew does about it |
| Environment | From the planet record: air, cold, storms, animals. A body on an airless moon freezes; a plant needs light and warmth |

How the gate works:

1. **Events are valid by construction** (3.1): a fault or repair event is a row of the vocabulary.
2. **Moves take the thing and its verb from slots**, filled from that row.
3. **Offline scan of every move:** any vocabulary noun written into a move as plain text is checked against the verbs allowed for it. A failure blocks the move.
4. **Assembled documents are scanned again** in simulation, because two true moves can join into something false (a part "back in" that the earlier move said was destroyed).
5. Every tell marth finds is added to the vocabulary as a row or a forbidden pair, and to the planted faults of 10.2.

### 6.2 Gate TG2: nobody states what their reader obviously knows

marth's example: a child who can hide a wanted man knows that everyone in the house can count. Writing it down is pointless.

- Every document has an intended reader and a purpose (3.3). Every move has a speech act and a list of asserted facts (4.1). Knowledge is computed from the log (2.2).
- **Rule:** a move with the speech act "inform" may assert a fact only if the intended reader does not know it. Common ground can never be the content of "inform".
- **A fact the reader knows may be stated only for a real reason the writer has**, and the reason is a field, not an excuse: the form demands it (a report restates for the record; a log records what its writer already knows), or the act is not informing (an order, a confession, mourning, a man steadying himself by writing a thing twice). Each such speech act has its own conditions.
- A document written to oneself informs nobody. It may record, count, vent, plan or confess.
- **Check:** mechanical, at planning time and again on the assembled document. A failure drops the move and takes the next; if none fits, the document is shorter.

### 6.3 Gate TG3: plausible behaviour and motive

For every character who acts or writes: who is this person, what do they want right now, who are they writing to, why did they leave this here, and would someone in their state do it or write it this way?

Three layers:

1. **By construction.** The document rules of 3.3 and the life rules of 3.1 are the first answer: no writer, state, reader, purpose, occasion and place, no document.
2. **The player-removed test,** applied by rule and by the reviewer: take the player out of the world. Is this note still written, and still left here? Does this body still lie this way? **A note that only makes sense as a clue for the player fails. A body posed for drama fails.** So does a key hint with no reason in the story for its place, and an act that helps the plot against the actor's own interest (a crew that never opens the one door between it and the thing it came for needs a reason it would give itself).
3. **A judging reviewer pass.** An Opus reviewer reads generated sites with their event logs and answers the questions above for each document and trace. It reports findings; it does not rewrite. It runs offline on samples and at every bank release. It cannot run in the game, so:

**Convenience budget (marth, 2026-12-22).** A "too convenient" placement (a journal left on the porch rail, an item dropped beside a guard detail) is allowed in at most 5% of generated sites. Gate 3 still flags every one; the generator keeps a convenient placement only while the share of sites carrying one stays at or under 5% (counted over the checked generations), and never more than one per site.

**Every finding becomes a rule.** Each tell found by marth or the reviewer is entered in a ledger (`tells.jsonl`) and closed in one of four ways: a planner or life rule, a vocabulary row, a retired or reworded move, or a new planted fault for the checker. The ledger is how gate 3 turns into something the run-time generator obeys.

**Calibration.** marth's blind reads are the standard. His marks on the twenty sites of each bank release (decision SD3) are the labelled set. The reviewer is trusted on the whole bank only once it finds at least 80% of what marth flagged in a set it has not seen (first value). B's run failed mostly on basic human behaviour, and its AI judges did not catch it; AI judges also preferred AI text in B's own blind test (B 10.4, 12). So the reviewer never replaces marth's reads; it extends them.

### 6.4 Gate OG: originality

Nothing from any Bethesda game ships, Starfield included. A's gate is built and calibrated (`k_gate.py`, `k_runs.py`, `k_names.py`); B adds a sixth corpus and two limits.

| Measure | Limit |
|---|---|
| Longest run of words shared with any game text or spoken line | 7 words or fewer. A run of 7 only if it is on a list of everyday phrases. Every shared run of 6 or 7 is listed for a reader |
| Share of 5-word runs found in the games | At most 8% (unrelated game texts share 2 to 3% with each other) |
| Share of 6-word runs (from B) | At most 2.9% |
| Names | No cast name equals a vanilla character's; no generated site name equals a vanilla location; setting names only from the whitelist |
| Retelling | A plot retold in new words is not caught by word runs. The writing model never sees game text. A reader model compares assembled sites with our own summaries of the coded vanilla stories: people, object and turn must not all match. Under the emergent method this also applies to life rules: a rule set that reproduces a known story with its particulars is changed |

- The index covers five games (5.9 million words, A). B's index adds the Oblivion Remaster (6.63 million words). Merge the two before the first bank build.
- The gate runs on every move **and** on 10,000 assembled documents, since joins create new runs.
- A's samples and A's document passed (A appendix B). The two example stories in `_local/story-examples/A/` state they are original but no gate run on them is recorded; run it in the next stage.

---

## 7. Seeding: the first chapter

### 7.1 Building the past

At first generation the site has a present and no past (A 8.4, B R3).

1. **Anchors.** The events the present requires: a founding by the builder; if the holder is not the builder, an end of the builder's era with an outcome the world rules allow in that zone; if the site is damaged, a cause the planet or the war layer can supply; if it is protected, the day protection began. Every layout feature that needs a reason is an anchor too: a secret, a sealed dead end, a damaged section, the reason for a load edge or a lift, the vault.
2. **Fill.** The life rules run forward from the founding to today between the anchors. The fill supplies the causes: why the venture failed, why the post fell.
3. **Freeze.** The result is stored with the snapshot, marked "seeded". From then on the log only grows, from real events. Later chapters never change the seeded past.

Synthesised history is **local**: it states nothing about other sites, named leaders or battles the war layer does not hold. People who left are "elsewhere". The zone status at founding is the status at campaign start unless the war layer knows better. The world rules bind seeded events exactly as real ones.

**Several candidate fills (from B R2, decision SD5).** The unseen past may be rolled a fixed, small number of times with the same anchors, and the planner keeps the fill that best meets the craft rules. This applies to the seeded fill only, never to real events. The number of tries is stored. Quiet outcomes must stay possible; the shares of full stories, anecdotes and trace-only sites are reported on the tuning harness.

### 7.2 Layout leads; the story may ask

By default the story is fitted to the layout, whose features become anchors. The anchor step runs before the layout step and may hand it **at most one request** (two for the largest sites), from a fixed list that is already the layout generator's vocabulary. A request is a preference among candidates that already pass the layout's own rules. It never relaxes a rule, and nothing is conjured that the architecture would not have (marth's rulings on architectural logic and on the loop-back).

| Event among the anchors | May ask for | If no candidate has it (from B) |
|---|---|---|
| Sickness, murder, something locked away, a last stand | A dead-end room near the boss room that can be shut | A shut locker, a grave outside; one barricaded room |
| Hiding, smuggling | The secret next to a given room | The secret where the layout put it |
| Accident, quake, attack | A damageable section | One blocked room |
| Dug too deep, hid too much | A second part behind a load edge or lift, with that reason. Only where the size and the site type allow one (marth: only when logically conceivable) | A sealed shaft without rooms |
| Forced entry | A second way in that the building would have | A forced main door |

- First value: 15% of sites carry a request; none in Lite, where a request instead picks a certified layout tagged with the feature (decision SD6; B proposed 25%).
- If no candidate has the feature within the candidate budget, the request is dropped and **the event is replaced, never the rule**.
- B's correction, kept as a caution: with fixed room purposes fewer sites could hold a pre-chosen story (78% against 99%, TEST). Emergent stories use the rooms that exist, so the gap should matter less. To be measured.

### 7.3 Order of one pass

Seed → snapshot of the world state → holder history and anchors → request → layout and its checks (unchanged) → room purposes and furnishing → layout features back as anchors → life fill in these rooms → planner → binding to slots → checks → dressing → stored.

Each step draws from its own stream `H(site identity, campaign id, step, counter)`. Integers only, fixed order of lists. The same inputs give the same site on every platform.

| Id | Check for the coupling |
|---|---|
| CP1 | Every secret, sealed room, damaged section, load-edge reason and vault has an event that explains it, and every such event leaves a trace |
| CP2 | Every anchor that needs a place got a room of the right purpose, or was dropped together with everything it caused. A dropped request appears in no event and no text |
| CP3 | A layout made under a request passes the layout's own rules with the request ignored |
| CP4 | On the tuning harness: the share of sites with a request stays in its band per planet, and layout distance fails no more often with requests than without |
| CP5 | Every seeded event satisfies the world rules against the stored snapshot; the seeded history ends exactly in today's holder, previous holder, zone and condition |
| CP6 | A stored log is never synthesised again. A lost one is rebuilt from the site record, and that is logged |
| CP7 | Events happen only in rooms that exist and had that purpose on that day; a shut room is never on the main line |

---

## 8. Chapters

A site's story is its history. A 4.14 and B section 6 agree on almost everything; the table of transitions (what each adds, keeps, replaces, removes) is A's and is not repeated here.

### 8.1 When a chapter opens and when it shows

- **Opens** on a change of holder or condition: founding, takeover by force, moving in, evacuation, homecoming, damage, repair begins, repair ends, abandonment, ruin, the player's assault.
- **Rolled** when the part of the site is next brought up to date, not when the war layer decides (A 8.8; decision SD7).
- **Shown** by the layout plan's clean-up rule: only while the player is not in that part, and for a change of holder only after 24 game hours. A save made inside loads exactly as saved.
- **Every text and trace appears on its own day** (from B 6.7). A new holder settles in over about two weeks: first the sign and the people, then the order, later the gossip. B's checker found the fault this prevents: a note the player could have read before it was written.
- The player's deeds enter later chapters unnamed: "an intruder", and whether the assault was silent or open (decision SD11).

### 8.2 Fading

By era (one holder's time), not by chapter (A 8.8).

| Era | How it is told |
|---|---|
| Present | Live behaviour, texts, traces |
| The one before | Stances, stacked terminal entries, one or two kept texts, whatever sealed and secret places hold |
| Two back | At most two traces in rooms in use, and whatever sealed and secret places hold |
| Older | One trace, and whatever a secret holds |

Never faded: the builder's identity, and anything in a secret or sealed place until the player or a repair opens it. A reference to a thing, person or text is removed or changed when its target fades (B, check CH7).

### 8.3 Who can appear again

marth's ruling, encoded (A 4.14 rules 1 to 10, B 6.4):

1. Militant holders who lose a site by force are dead. A survivor is the rare exception: at most one, and always with a role in the new chapter (captive, in hiding, fled, turned). Prisoners and retreating troops that the war layer counts (`WAR-DESIGN.md` 5.2) are held or gone elsewhere: they come from the force in the system, never from this site's own people.
2. The dead stay dead: never placed alive, no later text, never "seen".
3. Only the same faction, on recapture, brings one or two people who knew the dead. Another faction has stances, not memories.
4. Among soldiers and outlaws the tie is service: a comrade, or the commander who sent them. Family is rare there and commoner among civilian, settler and corporate holders. Weights are data (decision SD10).
5. Such a person knows only what they could know. A grief text that asks where she lies is written only when the answer is in the log (what the holder in between did with the bodies), or the text says the remains are gone.
6. Evacuated civilians are alive, and the same named people may come home (decision SD9).
7. Within one holder's time people persist until the log kills them.
8. Consequences carry over. A stash emptied stays empty. A door opened stays open.

Such ties should stay rare, so that one feels like an event: 5% of takeovers in B's simulation (TEST).

---

## 9. Consistency with the living site

In 93% of the 106 vanilla places where later occupants live on top of an older story, nothing shows that the occupants noticed (B 2.8 and 5, CODED). A Crimson Fleet crew occupies a plant with six bodies and two slates of the dead, and nothing reacts. Closing this is the clearest way to be better than vanilla, and it is what marth's living-state rule asks.

### 9.1 What survives a change of holder

A new holder clears the bodies (marth's ruling), blood and loose things in the rooms it uses. What it did with the dead is stored as a fact and may leave one trace: body bags on the pad, graves outside, nothing.

**A shut place is a time capsule.** Whatever is behind a sealed door, in a secret, or in a collapsed or hazardous part stays as it was. It is where old chapters live, and the only exception to the clean-up.

- The player must be able to reach or see it: a lock of the lowest level that the player can open and the garrison may not, an interior window, a vent, a gap in the rubble (B 5.1; interior observation windows are part of the furnishing ruling). A seal is never a closed edge of the layout, so the layout's reach rules hold unchanged (decision SD14).
- Once the player has opened it, the next holder finds it open and clears it. Some holders open it themselves.

### 9.2 Stances

Every element of an older era that the present holder could have met gets a stance, which decides props, texts and behaviour together: unaware, ignored, looted, cleared, sealed, repurposed, honoured, feared, exploited, cause, investigating, and (from B) **believes the wrong thing about it**. Defaults by faction, and what each faction does with the dead it finds, are in A 4.5.

**The corpse rule** (A 4.5). A human body may lie in a room the holder uses only if: nobody holds the site; or the holder is the cause and chose the place, within that faction's limit; or the room is not in the holder's use; or a live event is in progress or just over and the site is in the matching state; or the player made it. The rule is tested against the use state of every room, per part of the site (A 8.8).

**Somebody knows** (from B, check ST16). Where people live on an older story, at least one text, habit or trace of theirs refers to it.

### 9.3 World rules

| Id | Rule |
|---|---|
| WR1 | Civilian, settler and corporate holders found sites only in zones at peace. When the zone turns, the site is protected (an authority detail shares it) or evacuated alive, within a set time |
| WR2 | Raids on civilians are rare and answered. Every raid has a responder inside the response time and a response text: a report, a patrol, a grave with a name. Deaths among the protected are few, named and buried |
| WR3 | Civilians who lose a site are driven off or evacuated alive. A massacre of civilians needs a cause from a short list and stays under a quota (decision SD12) |
| WR4 | Militant sites are held by comrades; civilian sites carry family ties |
| WR5 | Who can be where follows the faction table and the capture matrix of `DESIGN.md` Phase 1b |
| WR6 | A child appears in texts and traces only and is never placed as an actor, since any site can turn violent. No harm to a child is shown or described |

Civilian sites therefore tell other stories: daily life, family, work, money, an evacuation, soldiers at the table, one bad night and the report of those who came to help. In B's model of 3,753 site histories, no civilian holder was driven out by force, 18% were evacuated, 10% protected, and 40 of 221 evacuated groups came home (TEST).

### 9.4 The living

Tiers as in A 4.10 and B 5.3, which agree. Decision SD13.

| Tier | The player gets |
|---|---|
| 0 Still life | Props and texts agree with holder and state |
| 1 The living fit the story | A guard at the sealed door, crews at the breach, a mourner at the grave, nobody in the feared room; the boss carries the name the papers use. Vanilla markers and lines only |
| 2 Events | The captive, alarm and lockdown, repair under way first; then one at a time, each behind its own probe |
| 3 Overheard vanilla talk | Only where free; the lines know nothing of our story |
| 4 New lines | Later. Transcripts first; no synthetic human voices |

A text that says someone is alive and here means that person is placed and named. A text that says someone is dead means no living actor carries that name.

---

## 10. Quality checks

### 10.1 Machine checks

One list, in the core, run on every generated site at run time and in the tools. A's ids are kept (SV, LV, MV, WV, TX, DV, CV, CC: A 4.11 and 4.14); CP is section 7.3. Additions from B and from this merge:

| Id | Check | From |
|---|---|---|
| SV6 | Walking order: what is marked forced or passed really is; WO1 to WO5 hold on the must-pass rooms | B ST2 |
| SV7 | Every document stands alone (WO6). Offline: a reader model without the other texts answers who, where, what is wrong | B ST15 |
| SV8 | A sealed place is not on the main line, holds no needed key, nobody lives there, sealing it cuts nothing else off, and the player can open it or look in | B ST12 |
| LV8 | Somebody knows (9.2) | B ST16 |
| MV5 | Nothing is shown before its day; a text of one chapter is not dated after the next began | B ST8, CH1 |
| MV6 | What was sold, buried, taken by the player or cleared never stands there later | B CH4, CH9 |
| MV7 | A person who returns to look for remains or a lost thing: it exists on the site, or a text says it is gone. One dead person lies in one place | B CH3e, CH3f |
| WV3 | Every raid on civilians has a response text; no bodies left lying | B PZ4, PZ5 |
| TG1, TG2 | Tell gates 1 and 2 (section 6), at planning and on the assembled document | this merge |
| DV4 | Repetition: no sentence twice in a site; the scope rule of 4.1 holds; tracked phrases included | A G-E5 |

**Story distance.** The layout plan keeps layouts 50% apart. Stories are compared the same way and never by their words: language models repeat plots while the wording looks fresh (B 7.3, citing Xu and others 2025). The signature of a site's story is its recognised pattern, cause, the kind of tie between its people, its returning thing, how it ends, how it is revealed, and its trace groups (B's traits on A's scope: the same planet and the 200 most recent sites). Weights are first guesses, to be set with marth's marks.

**Failing small.** A story that fails a check loses the failing text or trace; then it is cut to an anecdote; then to traces. A broken story is never shown. Every fallback is logged with its reason.

### 10.2 The separate checker and planted faults (from B)

B built its checker as a separate program that knows nothing about the generator, and tested it by planting faults in correct sites.

| B's result (TEST, on synthetic room graphs and five fixed story plans) | |
|---|---|
| 10,000 finished sites with 1 to 8 chapters | 0 rule breaks |
| Faults planted, 25 kinds (a note by a dead person, a body among calm people, civilians left in a war zone, a note not yet written...) | 36,904 of 36,904 found, each by the rule meant for it |
| A separate raid test | 1 of 9,707 missed: a raid on civilians without help. **Not yet looked into; it must be explained before the port** |
| 43,830 visits soon after a change | Nothing from the future |
| Old items stay where they were when a chapter is added | 8,484 of 8,484 |

The design keeps this as a requirement, in the same form as the layout plan's mutation tests:

- The checker is written from this document, not from the generator's code, and shares no code with it beyond the record formats.
- **Every check has a planted fault that only it catches.** A check without one does not count as built.
- New planted faults for the tell gates: a thing with a verb its vocabulary row forbids ("a cut bearing"); a destroyed part refitted; an "inform" move whose fact is common ground; a document with no reader; a note whose only possible reader is the player; a body with objects from no event.
- B's fixed story plans go; its checker, fault list and chapter replay are ported onto the event log. Prototype code: `_local/research-tools/story-opus/proto/`. A's unfinished draft of the generator: `_local/research-tools/story/storyx0.py`, `bank0.py`, `sheet0.py` (out of step with each other).

### 10.3 Gates for a bank release

| Gate | Pass mark |
|---|---|
| G-E1 Coverage | Over 100,000 simulated sites, every event and voice that occurs has three or more variants; gaps are listed |
| G-E2 Craft | 90% of sites planned as a full story meet four of CR1 to CR6; the rest were cut down to an anecdote |
| G-E3 Checks | Zero failures of any must check over 10,000 seeds in every scenario; every planted fault found by its own rule; the same seed gives the same bytes on Linux, under Wine and as WebAssembly |
| G-E4 Tell gates | TG1 and TG2: zero failures on every move and on 10,000 assembled documents. TG3: the reviewer's findings on a sample of 100 sites are all entered in the ledger and closed |
| G-E5 Originality | Section 6.4 on every move and on 10,000 assembled documents |
| G-E6 marth's blind read | Twenty generated sites with their event logs, read in place in the previewer. First marks: no contradiction between text, props and the living; no tell of kind 1 or 2; marth sets the mark for kind 3 and for "good" after the first set (decision SD3) |
| G-E7 Blind marks by readers | 100 generated sites mixed with vanilla Starfield sites, corpus rubric: mean 3.8 or more, 60% at 4 or more. Supporting evidence only: AI judges may prefer AI writing, and one reader's marks differ from another's by about 0.2 (A 8.8) |

Targets against vanilla Starfield (A 2.10, CODED): no text-bearing site without a story or traces (vanilla 21%); at most 15% of texts outside any story (51%); the room pays off every full story (68%); four or more beats in at least 60% (42%); a returning detail in at least 80% (42%).

---

## 11. Engine route for per-object text

Tier A work: Fable plans, a fresh Opus codes, another Opus reviews. Nothing of it is built or tested. Addresses are from `Starfield.exe` 1.16.244.0 and were read independently by both runs.

**The facts (READ, DATA).**

- In vanilla, one text means one record: no placed slate or terminal carries a text of its own (B 9.1).
- One function, 0x54E640 (id 45598), replaces tags in the text of the data slate menu, the book menu and the terminal menu, from data stored on the reference (`ExtraTextDisplayData`). The engine's own functions to attach label-to-number and label-to-form pairs to a reference can be called natively (0x543120 id 45389, 0x54E980 id 45600). The display-name getter 0x54E020 (id 45595) reads the same data.
- Text is fetched for slates in 0x15E3270 (id 91534) through 0x5DBB20 (id 47352), for paper books in 0x1E9DCF0 (id 113534), and for terminals through 0x16F8A70 (id 95326).
- Terminals also have a vanilla per-reference mechanism: dynamic menu items and body-text items.

**The route.** Text is assembled for each placed slate and terminal and exists in one campaign only, so a record per text no longer works.

1. **A few carrier records** in our plugin: an empty slate, an empty paper note, a generic terminal with entry slots.
2. **A document id on the reference.** When the generator places a carrier, the DLL attaches one label-to-number pair to it by the engine's own functions: our document id. This is the same data path vanilla's treasure maps use.
3. **One hook supplies the text.** When a menu asks for the text of a reference that carries our pair, the DLL assembles the document from its stored plan and the bank in the installed language, and hands it over. Whether the hook sits on the replacement function (A's E3) or at the fetch points (B's route C) is decided by probe P-S4. The title comes by the display-name path.
4. **Terminals** use the vanilla per-reference items if probe P-S5 passes, otherwise the same hook.
5. **A slate the player took** keeps its document id on the item. Its plan is never deleted from the side file, so it reads the same for ever. Without our DLL it shows as an empty slate.
6. Fixed functional texts (signs, labels) may stay ordinary records.

Fallback if items with different pairs stack or lose their pair in the inventory: a pool of carrier records, so each document held at one time has its own base form (B R5).

| Probe | Question |
|---|---|
| P-S3 | Do the pairs survive pick-up, stacking with a copy that has other pairs, dropping, save and load, and cell reset? |
| P-S4 | Is the hook point reached for slates, books and terminals alike; is the text buffer ours to replace; is there a second inlined copy? |
| P-S5 | Can terminal items and body texts be added and removed per reference at run time, for pooled terminals? |
| P-S6 | Does a slate created at run time rest on its slot and survive cell unload? |
| P-S7 | Letter and blood decals created at run time on kit walls and floors: spacing, cost of 30 letters |
| P-S8 | A dead actor created at run time: posture, persistence, the engine's clean-up |
| P-S10 to P-S13 | Display names on actors, bodies and containers; actors using furniture we place; overheard scenes with spawned actors; whether calm actors react to a set-dressing body |
| P-S14 | May a token stand for a whole sentence and contain further tokens? (Only matters if the hook is refused) |
| P-S15 | Does an open menu show the new text when the chapter changes while the save is loaded? (B SP2) |

All fit one test cell and one run of the test rig, with the layout plan's probe build.

---

## 12. Previewer integration

marth's ruling: every generator stage updates the first-person previewer (`_local/layout-examples/build.html`), and the story stage adds story texts and traces, occupants and condition states. The previewer is also where marth's blind reads happen, so it is part of gate G-E6, not a debug extra.

| Feature | What it does |
|---|---|
| **Notes and terminals in place** | Each slate, note and terminal stands at its slot on its furniture piece, in first person. Activating it opens a reading overlay with the assembled text, laid out like the game's slate and terminal screens. A terminal lists its entries newest first, older eras below |
| Traces and wall writing | Trace groups at their slots; words on walls and whiteboards spelled out; bodies, bags and graves where the log put them |
| The living | Occupants as markers with their name, pose and place (tier 1) |
| Chapter slider | Step the site through its history: each transition, and the days after it, so texts appear on their own day (from B's review sheet) |
| Condition states | In use, damaged, being repaired, abandoned |
| **Blind mode** (default for marth's reads) | Nothing but what a player would see |
| Inspect mode | For each document: the events it tells, writer, state, intended reader, purpose, why it lies here, the moves used. For each trace: its event and age. The event log beside the walk. Walking-order overlay: must-pass rooms; forced, passed, near |
| Checks panel | Check results and fallbacks for the site |
| Marking | marth marks a site and flags single texts or traces with a tell kind (1, 2, 3, other). Marks go to `review/labels.jsonl` like the layout marks; flags go to the tell ledger |
| Story sheet | One page per site for reading outside the walk: room by room in walking order with four lines (old, now, live, find), then the texts in full (A 7.1) |

- The story core is built from the same source as the layout core, for the game, the tools and the previewer, so what marth reads is what the game would show.
- **Public demo.** Our texts are original and may be shown there. Props appear as abstract shapes with our own labels; no vanilla form ids, editor ids or asset paths, as the publish check already requires. Whether the public demo shows stories at all is marth's call when the stage arrives.

---

## 13. What came from A, what from B

| Part | From A | From B |
|---|---|---|
| Method | Event log, life rules, planner with document, trace and craft rules, moves; "never a plot" as a testable rule | The viewpoint of a move (actor, target, witness); habit and object per person; real consequences; several candidate fills for the seeded past |
| Voice and examples | The voice and both worked examples the design aims at (marth's blind test) | Rules against tidiness, from its own blind test |
| Records | Event, person and snapshot fields; side file, chain hash, per-save state | Document and trace sizes; the time up to which a part was filled in; "taken" bits |
| Order of discovery | Dominators on the walk graph; the open and the deep reading | **The walking-order model**: forced, passed, near; must-pass rooms; stands-alone rule; a reward for understanding |
| Seeding | Anchors, fill, freeze; request as a preference among valid layouts; CP checks | The fallback when a request is refused; "replace the event, never the rule" |
| Living state | Time layers, eleven stances with faction defaults, the corpse rule, live tiers and events | **The 93% measurement**; "somebody knows"; the shut room must be reachable or visible; each text appears on its own day |
| Chapters and people | Transitions table, fading, continuity rules, world rules | Agreement on all of it; simulated shares for civilians and ties |
| Checks | The check families and bank gates | **The separate checker and the planted-fault harness**; story distance by traits, not words |
| Originality | The built and calibrated gate, name gate | The sixth corpus, the 6-word limit, plot comparison by a reader model |
| Engine | The replacement function, tags, the native attach functions, staging probes | The fetch points as alternative hook sites; the pool of carrier records |
| Not taken | Authored story sets and schemas (ruled out); the tableau target for bodies | Story packs and the writers' room for whole stories (ruled out); a record per text; optional outside language model; its example stories' handling of people |

---

## 14. Next stage

### Stage S-1: revise A's two example stories under the tell gates

Small, by Fable, reviewed by Opus. The purpose is to show marth the improvement the gates buy, on texts he has already read.

1. Write the first rows of the vocabulary that the two stories touch (pump, array and cipher core, door and cutting torch, leg wound, suit and vacuum).
2. Give every document its reader and purpose, and compute who knows what from the two event logs.
3. Apply TG1, TG2, TG3 and the originality gate. Change as little as possible; keep the voice.
4. Deliver both stories with a short list of what changed and which gate asked for it, for a second blind read.

Known and likely findings to start from (the reviewer pass will add its own):

| Story | Text | Gate | Finding |
|---|---|---|---|
| 2 | Farm log, raider's scrap, event 11 | TG1 | "Bearing cut out of the pump". Replace with a part one person can pull by hand in minutes and carry, that the pump cannot run without, and that goes back in undamaged |
| 2 | HQ log | TG2 | "Everybody in this house can count": the child states what she and every possible reader know |
| 1 | Wetherby's slate | TG2, repetition | "and I can count": the same phrase as story 2 |
| 1 | Captain's Word, events 15 and 16 | TG3 | The crew came for the intercept and leaves shut the one door between it and the box that makes the intercept work. The captain needs a reason he would give himself; the bosun needs a way to know the box is dead without opening the door |
| 2 | Ranger's journal, event 13 | TG3 | A lawman guarding a family counts a wounded raider who ran as dead and does not search at daylight. Either he searches and finds nothing, or the journal gives his reason |
| both | Endings | CR8 | Most texts end on a pointed line. Count it and let marth say whether it reads as a tell |

### Stage S-2: the first text-bank build

1. Finish the offline prototype for **one site type with three kinds of holder**: life rules, planner, assembly, on the event log (from A's `storyx0.py` draft), with B's checker and planted faults ported beside it.
2. The vocabulary for that site type.
3. A bank of about 600 moves (decision SD2), written by Fable, every move through the gates of section 6.
4. Twenty generated sites with their event logs, shown in the previewer with notes and terminals in place, for marth's blind read. This is the first real answer to whether assembled text holds up.
5. The first tell ledger from marth's flags; the reviewer calibrated against it.

Model roles: bank writing by Fable. The story core is tier B (a Sonnet agent codes from a spec, an Opus agent reviews), except where it touches the co-save and the side file, which is tier A. The engine route of section 11 is tier A and waits for the probe build.

---

## 15. Decisions for marth

One list. It merges A's S2 to S5 and S23 to S27 with B's S1 to S16.

**Already settled by marth's rulings, so dropped:** whether text comes from pre-written sets or from building blocks (A S2, B S1): building blocks, written by Fable. Whether the story may ask the layout for a feature (B S4, first half): yes, occasionally, layout leading. Room classes kept open for the story (B S4): replaced by the room-purpose ruling. How to read the layout plan's rule of one story set per six rooms (A S24): rooms have purposes and furnishing; the amount of story is SD4.

**Decided 2026-12-22: marth accepted SD1 to SD18 as recommended.**

| # | Decision | Options | Recommendation | Replaces |
|---|---|---|---|---|
| SD1 | Engine route for text | Carrier records, a document id on each reference, one hook (section 11); a record per text | The hook route, tier A, after probes P-S3 to P-S5. Without it there are no per-site texts | A S3, B S12 |
| SD2 | Prototype bank, and when to go on | 600 moves; about 1,000 | 600 for one site type and three holders. Release size set by coverage (G-E1). Go on to more site types only if marth's blind read of the twenty sites passes | A S4, B S11, B S13 |
| SD3 | What marth reads, and the pass marks | Bank entries; generated sites | Twenty generated sites with their logs per bank release, blind, in the previewer. Zero tells of kind 1 and 2; marth sets the mark for kind 3, for "good", and for pointed endings after the first set | A S5, B S13 |
| SD4 | How much story a site gets | Fixed shares by size; the log decides | The log decides, inside A's caps and word budgets. A quiet site gets an anecdote or traces | A S24, B S2 |
| SD5 | Several candidate fills for the seeded past | One; three; more | Three, seeded past only, never real events; shares of quiet sites reported | B R2 |
| SD6 | How often the story asks the layout for a feature | 0%; 15%; 25% | 15%, none in Lite; measured on the tuning harness | A S26, B S4 |
| SD7 | How much life is simulated | Rolled when a site is brought up to date; daily near the player; daily everywhere | Rolled when brought up to date, from the war layer's real events, then stored | A S27 |
| SD8 | May life at the site change what the player finds (sold rifles missing)? | No; yes, small | Yes, small, one way: props, stock and loot only. Never holders, raids, the war layer or the layout's reach | B S15 |
| SD9 | Evacuated civilians come home as the same named people | Yes, once a site; no | Yes, once | B S10 |
| SD10 | Numbers of the people rule | Survivor of a forced takeover 10% (A) or 5% (B), at most one; tie weights: A's table (relatives 3% among soldiers and outlaws, 38% among civilians) or B's (2 to 12%, settlers 60%) | 5% and A's table, as first values. marth's wording was "rare" | B S9 |
| SD11 | Later chapters react to how the player acted | Off; on, unnamed | On, unnamed, three variants of one line per holder kind | B S7 |
| SD12 | Peace-rule numbers and civilian deaths | Evacuated or protected 65 to 35 within 60 days; raid deaths capped at 2 (B) or 3 (A); massacre quota 5% with a cause list (A) or 2% and only in past chapters (B); frontier claims outside every authority: rarely (A) or never (B) | B's numbers: cap 2, quota 2%, past only. Frontier claims: none for now, since the ruling says civilians settle only where it is mostly peaceful | A S25, B S14 |
| SD13 | How deep live storytelling goes | Tiers 0 to 4 | Tiers 0 and 1 first; three events (the captive, alarm and lockdown, repair under way), then one at a time; transcripts for audio logs; no synthetic human voices | B S3, B S8 |
| SD14 | Story seals | A lock of the lowest level on a dead-end door, or a window or gap; a generic story key; none | Lowest-level lock, or a view in. Never a closed layout edge. What is behind it survives a takeover | A S23, B S4 |
| SD15 | Story slots | On furniture pieces from the G1 furnishing sheets plus four architectural roles; A's twelve roles on modules | On furniture pieces, agreed before pieces and modules are authored in number | new, from the furnishing ruling |
| SD16 | Tone limits | A list of themes never generated | Never: sexual violence, harm to children shown or described, suicide shown as method, real-world politics or religion, slurs. Children in texts and traces only. marth edits the list | B S5 |
| SD17 | Save and side-file budget | Keep the plan's 0.3 MB; grow | Story data goes in its own side file (about 1 KB a generated site) and 13 to 15 bytes a site per save. Measure before fixing the format | B S16 |
| SD18 | Public statement about AI-written text | | Declare it on Nexus with its tag (B reports a Nexus rule in force from 2 January 2027; to be re-checked at release); ask Bethesda before any upload to Creations | B S6 |

A's other decisions (S6, S7, S10, S13 to S18, S22 in A 7.3) were not part of this merge and stand as A recommended them until marth says otherwise.

---

## 16. Open points and risks

| Risk or open point | What is done about it |
|---|---|
| Assembled text does not read as well as the hand-worded examples | Stage S-2 answers it first, with marth's read as the test |
| Gate 3 cannot be run in the game | The tell ledger turns each finding into a rule, a vocabulary row, a retired move or a planted fault |
| AI reviewers miss what marth sees, or prefer AI text | The reviewer is calibrated against marth's flags and never replaces his reads |
| The same sentence or phrase met twice | Repetition rules of 4.1; coverage gate; tracked phrases |
| B's one missed planted fault (a raid on civilians without help) | Explain it before the checker is ported |
| B's must-pass counts and story-fit shares come from synthetic room graphs | Re-measure on real layouts after the G1 revision |
| The hook misbehaves, or items lose their document id | Probes first; the carrier pool as fallback |
| Staging (bodies, decals, poses) is known from data, not seen in the game | Each behind its own probe; tier 0 needs only P-S6 and P-S8 |
| Sizes in section 2 are sums, not measurements | Measure with the layout plan's timing test |
| The thin factions (Ecliptic, the First, the Armada) sound wrong | marth corrects the style rows once; keep their share of text low until then |

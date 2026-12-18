# Pseudo Hijack | What did you hear?

Gate 1.7 proposal · [32-second listening sketch](audio/row-eight.wav) · [Cast](story/CHARACTERS.md) · [Story timeline](story/BIBLE.md) · [Route conditions](missions/AAJ-406.md)

Tara hears the bell and looks down. By the time she looks up, someone else has supplied an explanation. Give the player the same clean chance to hear the bell before anyone explains it. Never score a character as guilty.

## Listen to Row Eight

| Time | Listen for | Purpose |
| --- | --- | --- |
| 00–08 | Airflow, a soft three-note figure and brass at 06 | Establish the bag as an ordinary object |
| 09–20 | Low pulse and a changed third note | Repeat the phrase with one detail altered, as happens in testimony |
| 21–27 | Score drops away. The same bell returns at 23 over the cabin bed | Compare the cue with and without music |
| 28–32 | Only the first two notes return | Leave room for an answer |

Original synthesized stereo study. No speech, third-party samples or simulated actor voices. The two bell strikes demonstrate mix contrast. Actual strikes follow the bag animation. Timings here are independent of the seventeen-second recording.

## Music and transitions

Use a shared 60 BPM, 4/4 clock. Start with D–A–E, let E fall to E-flat under pressure and withhold the last note at the final page. Commission no tracks for the prototype. Build three synchronized layers from original sounds, using a soft keyed tone, sustained low texture and muted pulse. Keep engine noise independent so music can disappear without breaking the sense of flight.

| State | Enter and exit | Sound |
| --- | --- | --- |
| Ordinary flight | Boarding and settled exploration | Warm keys with long gaps. Thin the sustain as sunset fades. |
| Watchful | A passenger challenges movement. Return after four calm seconds. | Introduce the pulse on the next beat. Hold its level through brief pauses. |
| Immediate danger | Authored hostage or intervention beat | One dry low impact, then a short pulse. Stop on handoff or injury. Avoid a victory cue. |
| Listening | Witness question, Dev's announcement or evidence playback | Prioritize speech immediately. Mute the score entirely for the hall recording and its comparison. |
| Aftermath | After F through G | Approach the pen with cabin air, paper and breath. Two notes may return after the statement. Keep all three choices equally restrained. |

Evidence playback overrides all other music states. Speech takes precedence over danger accents. Crossfade ordinary changes over one bar. Cancel pending accents on entry to dialogue or checkpoint restore. Never restart a cue merely because a player opens the evidence page.

## Sound palette and continuity

- **Cabin.** Layer low airframe vibration, soft directional vent hiss and faint upholstery movement. Change perspective near the galley and overhead panels. Use subdued, indistinct passenger reactions. Reserve intelligible words for scripted testimony.
- **Movement.** Gather three to five original takes each for carpet steps, galley soles, fabric, apron ties, tray catches and bag movement. Exclude the last take on repetition. Slight level variation is enough. Tie suspicious noise to the same contact the player hears. Never make a muted slider change AI hearing.
- **Row 8.** During boarding establish a small brass ring. At the crash, let the tray transient pass, then let the bag strike as Tara looks down. Caption [Bell rings] and show the fall. Keep the sound local to the bag and audible in mono. On R5 ring once as Arjun returns it to Tara, then stop loose-bag triggers. Never reuse the bell for menus or discoveries.
- **The page.** Let the borrowed pen click on the hearing packet at boarding. At G use a signature stroke, the loose pen tapping paper or the underline on “fastening” according to the page animation. In a fatal ending retain the chosen insert after the reaction. Avoid a click that implies the player signed when silent.
- **UI.** Short paper slides for switching accounts, a muted tap for selection and a distinct low double tap for an unavailable route. Keep visual labels and timer bars. No audio hint identifies a correct question.

## The seventeen seconds

Record one continuous original including the shared tail. Derive the public playback by starting that source at the chair scrape. Use an identical cut point, room tone, processing and caption on both versions. Retain a clean master. No randomized pitch, added stinger or different actor on replay.

| Relative time | Performance and transcript cue |
| --- | --- |
| −17 s | Joseph describes the chain in a hand. Keep the action ambiguous. |
| −12 s | Younger Arjun supplies the yellow raincoat in a question. |
| −9 s | Joseph asks who he means. |
| −7 s | Arjun points out the man carrying someone. |
| −3 s | A separate background survivor agrees about yellow. |
| 0 s | [Metal chair scrapes across concrete] marks the public clip start. |

Use the exact bilingual wording in the [bible](story/BIBLE.md). C private allows a full first listen in chapter 2. Chapter 3 then offers comparison instead of forcing a second surprise. C public delays first playback until chapter 3. Losing Meera's phone at D cannot mute Joseph's copy. Let players pause, replay, align both transcripts at zero and read without a timer. Leave the disputed speaker credit blank until identification. Caption the officer as “Voice 2” on the first pass.

## Dubbing brief

Cast seven principals and one distinct background line. Use the same Arjun and Joseph actors for 2022. Capture a neutral read and one under pressure from the [Hinglish audition lines](story/CHARACTERS.md). Preserve natural regional inflection. English subtitles must distinguish seeing, hearing and guessing.

| Role | Direction for the booth |
| --- | --- |
| Arjun | Quick, warm and almost amused. Record a second take where he inhales to interrupt, then waits. Let the younger voice sound busy and helpful. |
| Meera | Ask for confirmation as casually as asking about a seat number. Let a long pause invite an answer. |
| Faiz | Project over imagined shop machinery. Drop to conversational volume on the evening shift. Keep the words clear under strain. |
| Leela | Short instructions. Emphasize the difference between handling the coat and seeing anyone wear it. |
| Joseph | Read the signed account fluently. Break rhythm when recalling the chain. His younger “Kaun?” needs genuine uncertainty. |
| Tara | Allow a false start before clarifying hearsay. Keep “suna” intact even in the hurried take. |
| Dev | Speak evenly, breathe before reassuring the cabin. Capture clean audio for later PA processing. No cockpit scene. |
| Second survivor | A short, uncertain assent. Keep distinct from all present-day witnesses. |

Record dry mono WAV, 48 kHz, 24 bit. Keep takes separate by scene, speaker, line ID and take number. Record room tone per session. Document performer permission and intended uses before importing audio. No voice cloning planned.

## Mix and tests

Route dialogue, PA and recorded testimony through Voice. Route physical clues through SFX, cabin air through Ambience, score through Music and controls through UI. Each feeds Master with an independent volume control and true mute at zero. Start with a 5 dB music dip and 2 dB ambience dip during speech, 40 ms attack and 400 ms recovery. Do not dip speech with its own playback. Keep captions independent of mute.

Target a representative PC session around −24 LUFS integrated, ±2, with true peak at or below −1 dBTP. The standalone sketch measured −24.0 LUFS integrated, 5.4 LU loudness range and −8.8 dBTP using FFmpeg. It is 32 seconds, 48 kHz, 24-bit stereo. These figures apply only to the sketch.

For the playable slice, capture 2–5 minutes covering a busy aisle, dialogue and a quiet transition. Check headphones, laptop speakers, mono and all audio muted. Confirm the bell and scrape can be identified from captions alone, A and E timeouts still work, and reload never duplicates a line. Check the unscored testimony against the final actors' voices. These listening and gameplay tests remain pending.

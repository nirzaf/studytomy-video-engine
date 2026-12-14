# Studytomy video template

## Default delivery

Every real preview or production render keeps its original output and copies the complete published lesson folder plus the editable lesson JSON into `~/Videos/Studytomy/<lesson-id>/<render-id>/`. Dropbox mirrors that layout under `/Studytomy Videos/`. Each new Spot job gets a new render folder. Standalone local renders use a video fingerprint to make retries repeatable. Changed supporting files are kept under Revisions. Mock tests and benchmarks stay out of delivery.

In Codex, follow [the delivery instructions](../AGENTS.md) to finish pending uploads through the connected Dropbox plugin. The local receipt under `~/Videos/Studytomy/.delivery/` lists every source, destination, size and Dropbox content hash. A pending receipt is a checklist, not proof of upload. Dropbox readback is authoritative.

For unattended command-line uploads, install `python -m pip install -e ".[delivery]"` in the local environment. The Daytona runner includes this dependency. Configure a Dropbox Full Dropbox app with metadata read and file write access, using local environment secrets `DROPBOX_REFRESH_TOKEN`, `DROPBOX_APP_KEY` and, if needed, `DROPBOX_APP_SECRET`. A temporary `DROPBOX_ACCESS_TOKEN` also works. The Codex connector login is separate. Keep credentials outside project files. The runner downloads and deletes the Spot sandbox before contacting Dropbox. Update `STUDYTOMY_RTX4090_SPOT_RATE` when the estimated hourly rate changes.

To add later deliverables or retry a pending job, use its original output folder. Omit the extra arguments for a simple retry. Only supply files belonging to this lesson.

    python -m orchestrator.delivery output/LESSON_ID/RENDER_ID --extra "path/to/Narration Auditions" --extra path/to/review.jpg

If a subsequent render has replaced the working output, retry directly from the preserved local copy using the receipt path printed during delivery.

    python -m orchestrator.delivery --retry "path/to/receipt.json"

The retry command exits with code 2 while pending. It checks remote hashes and sizes with the SDK, skips exact matches and stops on conflicts. The render command reports its own success separately from delivery. Files over 8 MiB use upload sessions. Local copies remain available after failures. No worker credentials, external sharing links or deletions are required.

## Start a lesson

Open [the general template](lesson.json) for an English lesson with a hook, explanation, worked example, common mistake, practice question and recap. [The maths example](fractions.json) adds a fraction diagram. Both are complete scripts. Replace the example content before teaching a different lesson.

For a new topic, attach the source material to the project chat and use [the production prompt](PRODUCTION_PROMPT.md). To edit JSON yourself, run these commands from the repository root in the project Python environment.

```sh
python -m orchestrator.cli new lessons/water-cycle.json --title "The water cycle" --subject Science --year 5
```

The filename becomes the lesson ID. Use lowercase letters, digits, hyphens and underscores. The command fills in the title and class details and leaves the example scenes for you to rewrite. Add `--template fractions` for the maths structure. It refuses to overwrite existing files.

1. Set a single observable goal. Pick one question that shows whether the learner has achieved it.
2. Write the hook and the explanation. Use one short sentence per line in narrated cards. Give each scene a unique ID and a meaningful chapter title.
3. Replace the worked example and its visual data together. Show the reasoning. Introduce a plausible mistake and explain its correction.
4. Set a fresh question and a thinking interval. Keep the answer out of the prompt and hint. End with a new application.
5. Read the script aloud. Check spelling, units, names, diagrams and age suitability against your source.

## Direct the teacher and the screen

```json
{
  "id": "distance",
  "type": "recap_card",
  "title": "Reading distance",
  "badgeText": "WORKED EXAMPLE",
  "heading": "How far did we go?",
  "subheading": "Compare the units before you add.",
  "narration": [
    {"text": "The first path is 1 km.", "say": "The first path is one kilometre.", "reveal": "1 km = 1,000 m"},
    {"text": "The second path is 250 metres.", "reveal": "Add 250 m"},
    {"text": "What's the total?", "pause": 2},
    {"text": "That's 1,250 metres.", "say": "That's one thousand two hundred and fifty metres.", "speed": 0.9, "reveal": "Total distance = 1,250 m"}
  ]
}
```

| Field | How it works |
|---|---|
| text | Caption and default speech. Aim for one or two short lines on a phone. |
| say | Optional spoken wording for notation, abbreviations or difficult names. |
| speed | Optional absolute speech rate from 0.6 to 1.4. The default varies with punctuation. |
| pause | Seconds after this line, from 0 to 12. The scene end pause is separate. |
| reveal | On a title or recap card, introduce one item at the audio onset. Use up to four, with no separate bullets. Keep labels short. |
| focusLines | For vessels or animal comparisons, give the line numbers where items two and three start, such as [3, 5]. For the double loop, give the last three step starts. Count from 1. |
| studio | Enables sentence pacing, optional transition sounds, loudness mastering, chapters and selectable English captions. Use transitions false for speech only. |

For ordinary narration, a plain string also works. Question scenes use a string, a separate answerNarration and thinkingTimeSeconds. Use voice.name and voice.language together. The default is Grace on Kitten TTS 2 Nano. Mini retries the whole lesson with Grace if Nano fails to load or produces invalid speech. Select a voice supported by both models. The English locale controls script conventions and does not guarantee a British accent. Check manifest.json under narration for the model and fallback reason. Use --no-cache to retry Nano after a successful Mini render. No background music is added.

## Visual choices

- Use a narrated title or recap card for concepts, vocabulary, timelines or step-by-step reasoning. The shared renderer reserves the upper right for the official logo.
- For data and maths, see [angles](../lessons/angles.json), [number lines and graphs](../lessons/fractions_and_numberline.json) and [bar charts](../lessons/blood_journey.json). Check the scale and values before rendering.
- For measurable 3D objects, copy a precision_geometry scene from [the cylinder example](../lessons/cylinder.json). The SolidCraft backend supports cylinders and boxes.
- The [circulation lesson](../lessons/blood_journey.json) uses custom Blender animation and heartbeat effects. Use `--template circulation` for a related lesson and keep its scene IDs. The overlay text describes circulation. A new anatomical model or custom camera journey needs its own artwork, animation and renderer integration.
- Review the [schema](../schemas/lesson.schema.json) for supported fields. A new topic alone does not generate custom 3D assets.

## Produce and review

```sh
python -m orchestrator.cli validate lessons/water-cycle.json
python -m orchestrator.cli render lessons/water-cycle.json --preset preview
python -m orchestrator.cli render lessons/water-cycle.json --preset production
```

Local rendering requires the rebuilt C++ renderer, Python dependencies, FFmpeg and FFprobe. See [setup](../README.md). Preview uses 960 × 540 at 30 fps. The templates request 3840 × 2160 at 60 fps for production. For local timing checks only, append --mock-tts to preview. It produces tones in preview-mock. Never deliver mock output.

For a paid Daytona production render instead of the local production command, use the following with your Daytona credentials.

```sh
uv run --python 3.12 scripts/daytona_spot.py lessons/water-cycle.json
```

The runner requests a single Spot GPU, verifies the allocation, downloads and checks the package, then requests deletion. If interrupted, check daytona-v0 list. There is no on-demand fallback.

Find the MP4, selectable English subtitles, separate VTT, chapter metadata, WAV, compiled timeline and manifest under output/<lesson-id>/<preset-or-job>/. Loudness processing targets −16 LUFS and −1.5 dBTP on the MP4. Those are settings, not measurements. The WAV is the pre-master mix.

Before release, confirm mock_tts is false, inspection.ok is true, chapters and captions are present, and the final download plays. Watch the opening, each reveal and the answer on a phone. Listen for pronunciation, clipped words, long silences or distracting effects. Verify that labels never collide with the logo and no answer appears early. Save the original locally before sharing a smaller copy.


## 4K production review

To adapt the anatomy lesson use the following command from the project folder.

    python -m orchestrator.cli new lessons/heart-and-lungs.json --title "Heart and lungs" --subject Science --year 6 --template circulation

The circulation pack uses the intro and artery-ride IDs for the fly-through, and entry-hook for the heart and lungs. Review their English overlays in engine/scene_renderer.cpp before repurposing them. The animation loops last 8 seconds and 3.2 seconds respectively. Keep the 60 fps timebase for the generated images. Use the Spot runner for the complete pack. Local CLI previews need pre-rendered frame folders.

Choose studio.cyclesSamples from 128 to 256 for the circulation pack or a production geometry scene. Adaptive sampling can finish pixels early. Text and charts are drawn directly at the output resolution. A new type of 3D illustration needs its own model and scene design.

1. Compare anatomy, direction of flow, labels and colours against a cited reference. Get qualified review before describing a model as clinically validated. Document simplifications.
2. Check a frame at native size for material detail, noise, edge quality and logo clearance. Inspect the loop boundary and camera motion. Use low-density scattering only where it clarifies depth.
3. Read along with the narration. Slow down new terms and numbers, use natural pauses and allow time for answers. Check the final mix with captions both on and off.
4. Verify chart values, units, worked examples and answers against the source. Record what was checked and any remaining limits.
5. After download and deletion, use the following command with the current provider rate in USD per hour. The rate below is an example. The report uses request through confirmed deletion, which can include non-billable time.

    python scripts/render_report.py output/LESSON/JOB --rate 0.57

Keep the MP4 and report together. Keep original renders when creating a revision.

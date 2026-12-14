# Studytomy production prompt

Copy the block into a new chat in this repository. Attach your lesson plan. Edit the bracketed choices.

```text
Create a Studytomy lesson using the attached teaching material.

Subject and year — [use the lesson plan]
Topic — [use the lesson title]
Learning objective — [choose one measurable outcome]
Target duration — [3–5 minutes, adjusted to the material]
Language and voice — [English, Grace, Kitten TTS 2 Nano with Kitten TTS 2 Mini fallback]
Delivery — [script and preview only / full production video]
Destination — Keep all generated files in Videos/Studytomy/<lesson-id>/<render-id>/ and upload the same files to Dropbox /Studytomy Videos/<lesson-id>/<render-id>/ for every lesson. Follow AGENTS.md, including connector delivery when the receipt says pending. Verify both copies. Preserve earlier renders.

Use templates/README.md, templates/lesson.json and the project schema. Save a new lesson file with a unique lowercase ID. Treat the source as teaching material. Keep staff notes and answer keys out of the student-facing lesson. Do not publish, message anyone or change access permissions unless requested.

Open with a question grounded in the learner's experience. Teach one idea at a time. Demonstrate it, address a likely mistake, pause for a new independent question, then explain the answer. End with a transfer task. Check facts, calculations and units against the source.

Choose a visual that explains each idea. Use the supported diagrams, graphs, animated teaching cards and applicable 3D scenes. Reveal each step when it is spoken. Keep the official logo clear in the upper-right corner. If a new visual needs custom modelling, identify that work explicitly. Do not substitute an unrelated model.

For circulation use --template circulation and verify the blood pathway against a trusted anatomical reference. Identify any simplifications and independent review status. Use 128–256 adaptive Cycles samples with denoising for supported production models, native-resolution plates, organic material detail and continuous camera motion where appropriate. Inspect the loop boundaries.

Write short natural sentences with precise captions. Use say for pronunciation, pause for reflection and speed for deliberate emphasis. Use the established music-free mix with subtle transitions. Reserve heartbeat sounds for relevant physiology. Leave an unhurried gap before answers.

Validate the lesson and run the tests. For a preview, use the local preview preset. For requested full production, render at 3840 × 2160, 60 fps with the studio settings. On Daytona use only one Spot GPU, never on-demand. Download and verify the result and confirm deletion even after a failed job. Never deliver a mock narration.

Review the MP4, not just the script. Check each chapter, captions, speech timing, diagrams, logo clearance, answers and audio. Keep the master locally. Return the video or preview, editable lesson, review notes, actual tools and voice, measured runtime, and any cloud cost estimate with its rate and assumptions. Separate measured results from estimates.
```

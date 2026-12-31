# Cutscene subtitles

**Movies → Subtitles** works with PC VQA files and PS1 STR movies from your own disc.
If you use the Original main menu, open **Options → Movies** first. You can also choose the
subtitle language under **Options → General** or on the sound page of the setup guide. The choice
is independent of the interface, voices and cutscene language. It starts at **Off**.

1. Select a movie. Open **Subtitles** and choose English, French, German, Spanish, Russian, Dutch,
   Ukrainian or Simplified Chinese.
2. If you already have a subtitle file, use the exact filename displayed under the movie title.
   See [Using a file](#using-a-file) below. Otherwise, set up the local tools on a computer.
3. Choose **Create for this movie** and then **Play**. **Create for all movies** uses the copies
   available in the gallery, with the same language and disc preferences as playback. It skips
   existing files, including edits. The counter shows how many files were saved or kept and how many
   movies had no speech or failed. Cancel stops the current job and keeps the finished files.
4. Captions follow the playing movie, including campaign scenes and the startup intro when enabled.
   **Off** hides captions and keeps your files. Turning off cutscenes still skips them during play.

## Generating captions on a computer

Generation is optional on macOS, Windows and Linux. It uses two local programs.

| Program | Use |
| --- | --- |
| [whisper-cli from whisper.cpp](https://github.com/ggml-org/whisper.cpp) | Detect speech and transcribe it, or translate to English. Use a multilingual build with voice activity detection, word timestamps and JSON output. |
| [llama-completion from llama.cpp](https://github.com/ggml-org/llama.cpp) | Translate speech into a different language other than English. A native-language transcription only needs Whisper. |

On a Mac with Homebrew, install both programs with `brew install whisper.cpp llama.cpp`. Restart
OpenD2K after installation. On Windows place the tools and their required libraries beside the game
executable, or set the paths explicitly. On macOS and Linux the game also checks
`/opt/homebrew/bin`, `/usr/local/bin` and `/usr/bin`. To select a program yourself, set
`D2K_WHISPER_CLI` or `D2K_LLAMA_COMPLETION` to an absolute path to the executable before starting
the game. Use locally installed programs that you trust.

**Download models** shows how much is missing. This is a separate step and requires an internet
connection to Hugging Face. The game checks the model sizes and SHA-256 digests before use.
The pinned revisions and digests are in
[subtitle_models.cpp](../src/platform/subtitle_models.cpp).

| Folder contents | Size |
| --- | --- |
| [Silero voice detector](https://huggingface.co/ggml-org/whisper-vad) and [multilingual Whisper Small](https://huggingface.co/ggerganov/whisper.cpp) | 489 MB together |
| [Qwen3 4B Instruct 2507, Q4_K_M](https://huggingface.co/unsloth/Qwen3-4B-Instruct-2507-GGUF) for translation | 2,498 MB more |

With both tools installed, a non-English selection offers the speech and translation models
together. With only Whisper installed you can still transcribe a movie in its spoken language
or translate it to English. To reuse verified files or store
models on an external drive set `D2K_SUBTITLE_MODEL_DIR` to the absolute path of a directory
containing them. By default they go into `Subtitles/models` in the game data folder opened from
the subtitles page. If verification fails, move the offending model aside before downloading again.
Allow additional space for temporary audio. Translation may take several minutes per movie.

OpenD2K decodes the sound locally. The model download sends no movie names, audio or dialogue.
Once the tools and models are installed you can generate captions offline. Temporary audio and
model output are removed on completion or cancellation. The game ships without dialogue files.
Keep your generated files private. Local recognition and translation can get names, timing or
wording wrong, especially when music or battle sounds mask the voice.

## Using a file

On a computer select **Open data folder** and open its `Subtitles` subfolder. Create the folder if
necessary. Save a plain UTF-8 SubRip file with the exact name from the selected movie and language.
The name includes a short identifier based on the source movie. Different cuts, dubs and disc
versions can need different timings. If you change a movie, reselect it in the gallery.

You can edit these files in a text editor. Use increasing start times, one cue at a time. Leave a
blank line between cues. For example, a test with invented dialogue might read

```srt
1
00:00:01,300 --> 00:00:03,700
All vehicles ready.

2
00:00:04,200 --> 00:00:06,000
Open the gate.
```

Reopen the movie to see edits. To regenerate one, first move the current SRT somewhere safe.
Malformed tracks are ignored and left in place. Files are limited to 1 MiB, 4,096 cues and 1,024
UTF-8 bytes per cue. The player wraps and balances short lines for the display.

## Phone, tablet and TV

Use the same movie and language as on your computer. Open **Movies → Subtitles → Receive files
over Wi-Fi** and select just the matching SRT in your browser on the local network.
The receiver accepts one valid, correctly named track at a time and keeps
any file already there. It never lists your subtitles for download. You can also copy files to
the app's `Subtitles` folder in Files on iPhone or iPad, or the app's external files on Android.
On Apple TV use the receiver. Generation and model downloads are available on computers.

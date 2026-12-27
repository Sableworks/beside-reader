# Beside Reader

Beside Reader is a local reader for DRM-free EPUB books. It marks harder English or German words for a chosen level and places short Polish glosses beside the text.

Created by **Mateusz Blumensztajn** / **Sableworks**.

There is a browser reader and a PocketBook edition for the Verse Pro Color.

## What it does

- Start by choosing the book language, English or German, and a level: B1, B2, C1, or C2. Nothing is preselected. The choice is remembered.
- Open a DRM-free EPUB, or the sample story for the chosen language. The other sample stays hidden.
- The last opened book can be reopened from the start screen, at the page where reading stopped.
- The book is analysed once. The result stays cached until the book or the level changes.
- Hard words and phrases are bold. The first time a word appears in a chapter, a Polish gloss appears beside the page. Later repeats in that chapter stay bold and are not glossed again.
- If a page would show too many glosses, the rarest words are kept.
- Hover a marked word to see a short dictionary cloud. There is no extra click.
- Changing the type size repaginates the chapter. It does not analyse the book again.

There are no exercises, and the text is not simplified.

## Screenshots

- [`photos/beside-start.png`](photos/beside-start.png) — start screen
- [`photos/beside-reader-en.png`](photos/beside-reader-en.png) — English sample with glosses
- [`photos/beside-reader-phrase.png`](photos/beside-reader-phrase.png) — phrases and later repeats
- [`photos/beside-dictionary.png`](photos/beside-dictionary.png) — dictionary cloud on hover
- [`photos/beside-reader-de.png`](photos/beside-reader-de.png) — German sample

## Run it

Download [`beside-reader.html`](beside-reader.html) and open it in a browser. The file already contains the reader, both gloss dictionaries, and the sample books, so it opens from disk.

To rebuild the single file after changing the reader or the gloss data:

```bash
python3 scripts/build_standalone.py
```

## Sample books

- [`samples/the-glass-key.epub`](samples/the-glass-key.epub) — English
- [`samples/der-glaeserne-schluessel.epub`](samples/der-glaeserne-schluessel.epub) — German

Both stories are original showcase texts. At B1 the reader marks many useful words. At C2 only the rarest words stay marked. The same books are built into the PocketBook app.

## PocketBook

The device app is a native InkView program for the **PocketBook Verse Pro Color (B300)**. The on-device UI is in Polish. Other PocketBook models are untested.

### Download

**[Download the latest release](https://github.com/Sableworks/beside-reader/releases/latest)** — ZIP with `beside.app` and the `beside-reader` data folder, ready for the PocketBook. No build tools required.

GitHub does not allow uploading a bare `.app` file, so the binary ships inside the ZIP.

On the reader, hard words are bold. The first time a word appears in a chapter, a short Polish gloss sits in the right margin. Later repeats stay bold and are not glossed again. If a page would show too many glosses, the rarest words are kept. Tap a marked word to open the short gloss, plus a PocketBook dictionary entry when one is installed.

The splash matches the other Sableworks device apps: the Sableworks mark, then the Beside Reader mark. Tap or press a key to skip it.

### Install on device

1. Download the ZIP from the [latest release](https://github.com/Sableworks/beside-reader/releases/latest) and unzip it.
2. Copy `beside.app` to `applications/` on device storage (`/mnt/ext1/applications/`).
3. Copy the `beside-reader` folder to the root of the same storage (`/mnt/ext1/beside-reader/`). That folder must contain `en-pl.brl` and `de-pl.brl`. The showcase books are already inside the app.
4. On macOS, copy with `cp -X` and then delete any `._beside.app` or `._beside-reader` files. Those AppleDouble files show up in the launcher as broken apps and return to the home screen. `pocketbook/install_device.sh` does this copy when the reader is mounted at `/Volumes/PB634K3`.
5. Disconnect USB. With PC Link still active, the app often cannot see files.
6. Launch **Beside Reader** from the applications menu.

A ready-to-copy tree can be assembled as `pocketbook/dist/`:

```text
beside.app
beside-reader/en-pl.brl
beside-reader/de-pl.brl
```

Language, level, type size, and the last reading position are saved in `/mnt/ext1/system/beside.ini`. Analysed books are cached under `/mnt/ext1/system/beside/`.

### Controls

| Action | Gesture / key |
| --- | --- |
| Next / previous page | Tap the right or left third of the page, or **► / ◄** |
| Gloss for a marked word | Tap the word |
| Type size | **A−** / **A+** in the footer |
| Previous folder | **Wstecz**, or **Back** |
| Leave the book | **Wstecz** in the reader footer, or **Back** |
| Start screen | **Start** |
| Exit | **Home** |

### Build from source

The Docker image `pb-rsvp-builder` already contains the PocketBook ARM toolchain, libzip, and libxml2.

```bash
python3 pocketbook/pack_lexicon.py
python3 scripts/build_samples.py
python3 pocketbook/embed_samples.py
docker run --rm --platform linux/amd64 -v "$(pwd):/project" -w /project/pocketbook pb-rsvp-builder \
  -c 'mkdir -p build && cd build && cmake -DCMAKE_TOOLCHAIN_FILE=/SDK/share/cmake/arm_conf.cmake .. && cmake --build .'
```

Output: `pocketbook/build/beside.app`.

Host smoke test for lookup, without the InkView SDK:

```bash
cc -O2 -Wall -o /tmp/beside_host pocketbook/tests/host_smoke.c pocketbook/lexicon.c pocketbook/analyze.c
/tmp/beside_host pocketbook/data/en-pl.brl
```

## Tests

```bash
node tests/beside_checks.mjs
cc -O2 -Wall -o /tmp/beside_host pocketbook/tests/host_smoke.c pocketbook/lexicon.c pocketbook/analyze.c
/tmp/beside_host pocketbook/data/en-pl.brl
```

## Rebuild the gloss data

The compact gloss files in [`data/`](data/) are built from the Sableworks English–Polish and German–Polish dictionary sources:

```bash
python3 scripts/build_data.py
python3 scripts/build_samples.py
python3 pocketbook/embed_samples.py
python3 scripts/build_standalone.py
```

`scripts/build_data.py` expects those source files at `../Pocketbook dic/build/en-pl.txt` and `de-pl.txt`, and uses word frequency data from `wordfreq`.

## Licence

The reader code is MIT. See [`LICENSE`](LICENSE).

Dictionary glosses come from Wiktionary, Kaikki, and FreeDict material already used by the Sableworks dictionaries, and remain **CC BY-SA**. Frequency ranks come from `wordfreq`, whose data are also CC BY-SA. See [`ATTRIBUTION.md`](ATTRIBUTION.md).

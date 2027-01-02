// SPDX-License-Identifier: AGPL-3.0-only
//
// The picture a page shows, put on a canvas (docs/hosts.md §16, #718, #719).
//
// Two things are laid over one another. The picture is the program's pixels,
// 320 to 424 by 200 of them, each made a block of the display's. And a part
// of it, the 3D view while `smooth-view` is on, is drawn at the display's own
// pixels: drawn any smaller and enlarged by the browser it would be neither
// sharp nor still. So the canvas has as many pixels as its box has on the
// display, whatever the size of the box and the zoom of the page, and nothing
// is scaled after it is drawn.
//
// `PictureCanvas` is the page's; `shownPicture()` is the same picture in an
// array, for a driver and a test that have no canvas.

/// The box a page shows the picture in, in CSS pixels, when it has the room:
/// two to each of its own, and down a fifth more for the wide picture, which
/// is 16:9 at its full width (index.html's `#screen.wide`).
export function pictureBox(machine) {
  const width = machine.pictureWidth();
  return { across: 2 * width, down: width === machine.frameWidth() ? 400 : 480 };
}

/// The composed picture as `across` by `down` pixels of red, green, blue and
/// 255 a byte each, what the program drew by the pixel under the middle of
/// each and the fine part over it.
export function shownPicture(machine, across, down) {
  const out = new Uint8ClampedArray(across * down * 4);
  const width = machine.pictureWidth();
  const height = machine.pictureHeight();
  const pixels = machine.pictureView();
  const palette = machine.picturePaletteView();
  for (let y = 0; y < down; ++y) {
    const row = Math.floor(((2 * y + 1) * height) / (2 * down)) * width;
    for (let x = 0; x < across; ++x) {
      const entry = pixels[row + Math.floor(((2 * x + 1) * width) / (2 * across))] * 3;
      const at = (y * across + x) * 4;
      out[at] = palette[entry];
      out[at + 1] = palette[entry + 1];
      out[at + 2] = palette[entry + 2];
      out[at + 3] = 255;
    }
  }
  const part = machine.pictureFine(across, down);
  if (part === null) return out;
  const fine = machine.drawPictureFine(across, down);
  for (let y = 0; y < part.down; ++y) {
    const from = y * part.across * 4;
    out.set(
      fine.subarray(from, from + part.across * 4),
      ((part.top + y) * across + part.left) * 4,
    );
  }
  return out;
}

export class PictureCanvas {
  #canvas;
  #ctx;
  #picture = null;
  #pictureData = null;
  #fine = null;
  #fineData = null;
  #changes = null;
  #measured = null;

  constructor(canvas) {
    this.#canvas = canvas;
    this.#ctx = canvas.getContext('2d');
    // How many of the display's pixels the box has, where the browser says:
    // at a zoom of 110% it is not quite a multiplication.
    if (typeof ResizeObserver === 'function') {
      const observer = new ResizeObserver(([entry]) => {
        const exact = entry.devicePixelContentBoxSize?.[0];
        this.#measured = exact
          ? {
              across: exact.inlineSize,
              down: exact.blockSize,
              width: canvas.clientWidth,
              height: canvas.clientHeight,
              ratio: globalThis.devicePixelRatio,
            }
          : null;
      });
      try {
        observer.observe(canvas, { box: 'device-pixel-content-box' });
      } catch {
        // A browser that cannot say: the multiplication will do.
      }
    }
  }

  #size() {
    const ratio = globalThis.devicePixelRatio || 1;
    const width = this.#canvas.clientWidth;
    const height = this.#canvas.clientHeight;
    const known = this.#measured;
    if (known && known.width === width && known.height === height && known.ratio === ratio) {
      return known;
    }
    return {
      across: Math.max(1, Math.round(width * ratio)),
      down: Math.max(1, Math.round(height * ratio)),
    };
  }

  /// Put `machine`'s picture on the canvas. After `composePicture()`, and
  /// after whatever changes the size of the canvas's box.
  draw(machine) {
    const { across, down } = this.#size();
    if (this.#canvas.width !== across || this.#canvas.height !== down) {
      this.#canvas.width = across;
      this.#canvas.height = down;
    }
    // Every time: a canvas given a size forgets this.
    this.#ctx.imageSmoothingEnabled = false;
    this.#drawPicture(machine);
    this.#ctx.drawImage(this.#picture.canvas, 0, 0, across, down);

    const part = machine.pictureFine(across, down);
    if (part === null) {
      this.#changes = null;
      return;
    }
    const changes = `${machine.pictureFineChanges()} ${across} ${down}`;
    if (changes !== this.#changes) {
      if (this.#fineData?.width !== part.across || this.#fineData?.height !== part.down) {
        this.#fine = surface(part.across, part.down);
        this.#fineData = this.#fine.createImageData(part.across, part.down);
      }
      this.#fineData.data.set(machine.drawPictureFine(across, down));
      this.#fine.putImageData(this.#fineData, 0, 0);
      this.#changes = changes;
    }
    this.#ctx.drawImage(this.#fine.canvas, part.left, part.top);
  }

  #drawPicture(machine) {
    const width = machine.pictureWidth();
    const height = machine.pictureHeight();
    if (this.#pictureData?.width !== width || this.#pictureData?.height !== height) {
      this.#picture = surface(width, height);
      this.#pictureData = this.#picture.createImageData(width, height);
      // Every pixel is opaque; set once rather than every frame.
      this.#pictureData.data.fill(255);
    }
    const pixels = machine.pictureView();
    const palette = machine.picturePaletteView();
    const data = this.#pictureData.data;
    for (let i = 0; i < pixels.length; ++i) {
      const entry = pixels[i] * 3;
      const out = i * 4;
      data[out] = palette[entry];
      data[out + 1] = palette[entry + 1];
      data[out + 2] = palette[entry + 2];
    }
    this.#picture.putImageData(this.#pictureData, 0, 0);
  }
}

/// A canvas nobody sees, by its context.
function surface(width, height) {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  return canvas.getContext('2d');
}

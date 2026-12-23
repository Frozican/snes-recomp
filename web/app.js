const fileInput = document.querySelector("#rom");
const statusEl = document.querySelector("#status");
const details = document.querySelector("#details");

function u16(bytes, offset) { return bytes[offset] | (bytes[offset + 1] << 8); }
function text(bytes, start, length) {
  return Array.from(bytes.slice(start, start + length), b =>
    b >= 32 && b <= 126 ? String.fromCharCode(b) : " "
  ).join("").trim();
}
function render(rows) {
  details.replaceChildren();
  for (const [key, value] of rows) {
    const dt = document.createElement("dt");
    const dd = document.createElement("dd");
    dt.textContent = key;
    dd.textContent = value;
    details.append(dt, dd);
  }
}
fileInput.addEventListener("change", async () => {
  const file = fileInput.files?.[0];
  if (!file) return;
  try {
    const raw = new Uint8Array(await file.arrayBuffer());
    const copier = raw.length % 1024 === 512;
    const bytes = raw.subarray(copier ? 512 : 0);
    const candidates = [
      { name: "LoROM candidate", offset: 0x7fc0, mode: 0 },
      { name: "HiROM candidate", offset: 0xffc0, mode: 1 },
      { name: "ExHiROM candidate", offset: 0x40ffc0, mode: 5 }
    ];
    let chosen = candidates.find(c => bytes.length >= c.offset + 0x40 &&
      (bytes[c.offset + 0x15] & 0x0f) === c.mode);
    if (!chosen) chosen = candidates.find(c => bytes.length >= c.offset + 0x40);
    if (!chosen) throw new Error("File is too small for known SNES header locations.");
    const o = chosen.offset;
    const mode = bytes[o + 0x15];
    const hex = n => "0x" + n.toString(16).padStart(2, "0").toUpperCase();
    render([
      ["File", file.name],
      ["File size", raw.length.toLocaleString() + " bytes"],
      ["Copier header", copier ? "Detected (512 bytes)" : "Not detected"],
      ["Internal title", text(bytes, o, 21) || "(blank / invalid)"],
      ["Header candidate", chosen.name],
      ["Map mode", hex(mode)],
      ["Cartridge type", hex(bytes[o + 0x16])],
      ["ROM size code", hex(bytes[o + 0x17])],
      ["RAM size code", hex(bytes[o + 0x18])],
      ["Region code", hex(bytes[o + 0x19])],
      ["Version", hex(bytes[o + 0x1b])],
      ["Checksum", "0x" + u16(bytes, o + 0x1e).toString(16).padStart(4, "0").toUpperCase()],
      ["Checksum complement", "0x" + u16(bytes, o + 0x1c).toString(16).padStart(4, "0").toUpperCase()]
    ]);
    statusEl.textContent = "Local inspection complete. Header location and mapping are preliminary candidates, not full ROM validation.";
  } catch (error) {
    statusEl.textContent = error.message;
    render([["Status", "Could not inspect this file"]]);
  }
});

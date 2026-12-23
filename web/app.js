const fileInput = document.querySelector("#rom");
const statusEl = document.querySelector("#status");
const details = document.querySelector("#details");
const exportButton = document.querySelector("#export");
let latestReport = null;

const u16 = (b, p) => b[p] | (b[p + 1] << 8);
const hex = n => "0x" + n.toString(16).padStart(4, "0").toUpperCase();
function printable(bytes, start, length) {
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
function scoreCandidate(bytes, c) {
  if (bytes.length < c.offset + 0x40) return null;
  const p = c.offset;
  const mode = bytes[p + 0x15];
  const complement = u16(bytes, p + 0x1c);
  const checksum = u16(bytes, p + 0x1e);
  const reset = u16(bytes, p + 0x3c);
  let score = 0;
  if ((mode & 0x0f) === c.mode) score += 4;
  if (((complement ^ checksum) & 0xffff) === 0xffff) score += 3;
  if (reset >= 0x8000 && reset !== 0xffff) score += 3;
  if (printable(bytes, p, 21).length >= 4) score += 2;
  if (bytes[p + 0x17] <= 0x0d) score += 1;
  return { ...c, score, mode, complement, checksum, reset,
    title: printable(bytes, p, 21), cartridgeType: bytes[p + 0x16],
    romSizeCode: bytes[p + 0x17], ramSizeCode: bytes[p + 0x18],
    regionCode: bytes[p + 0x19], version: bytes[p + 0x1b] };
}
function sum16(bytes) {
  let sum = 0;
  for (const b of bytes) sum = (sum + b) & 0xffff;
  return sum;
}
function regionName(code) {
  return ({0:"Japan",1:"USA",2:"Europe",3:"Sweden",4:"Finland",5:"Denmark",
    6:"France",7:"Netherlands",8:"Spain",9:"Germany",10:"Italy",11:"China",
    12:"Indonesia",13:"Korea",14:"International",15:"Canada",16:"Brazil",
    17:"Australia",18:"Other" })[code] ?? "Unknown (" + code + ")";
}
function mappingName(name) { return name.replace(" candidate", ""); }

fileInput.addEventListener("change", async () => {
  const file = fileInput.files?.[0];
  if (!file) return;
  exportButton.disabled = true;
  latestReport = null;
  try {
    const raw = new Uint8Array(await file.arrayBuffer());
    const copier = raw.length % 1024 === 512;
    const bytes = raw.subarray(copier ? 512 : 0);
    const candidates = [
      { name:"LoROM candidate", offset:0x7fc0, mode:0 },
      { name:"HiROM candidate", offset:0xffc0, mode:1 },
      { name:"ExHiROM candidate", offset:0x40ffc0, mode:5 }
    ].map(c => scoreCandidate(bytes,c)).filter(Boolean).sort((a,b)=>b.score-a.score);
    if (!candidates.length) throw new Error("File is too small for known SNES header locations.");
    const h = candidates[0];
    const report = {
      tool:"SNES Recomp ROM Inspector", schemaVersion:1,
      file:{name:file.name,size:raw.length,romSize:bytes.length,copierHeader:copier},
      header:{title:h.title,mappingCandidate:mappingName(h.name),confidenceScore:h.score,
        mapMode:h.mode,cartridgeType:h.cartridgeType,romSizeCode:h.romSizeCode,
        ramSizeCode:h.ramSizeCode,regionCode:h.regionCode,region:regionName(h.regionCode),
        version:h.version,checksum:h.checksum,checksumComplement:h.complement,
        checksumComplementValid:((h.checksum ^ h.complement)===0xffff),
        resetVector:h.reset,headerFileOffset:(copier?512:0)+h.offset},
      computed:{simpleByteSum16:sum16(bytes)},
      warnings:[
        "Header selection is heuristic; unusual cartridges and enhancement chips may need special handling.",
        "The byte-sum is informational and is not a validated SNES cartridge checksum.",
        "This report does not prove that the ROM can be reconstructed as a native game."
      ],
      candidates:candidates.map(c=>({name:c.name,score:c.score,offset:c.offset}))
    };
    latestReport = report;
    const rows = [
      ["File",file.name],["File size",raw.length.toLocaleString()+" bytes"],
      ["ROM data",bytes.length.toLocaleString()+" bytes"],
      ["Copier header",copier?"Detected (512 bytes)":"Not detected"],
      ["Internal title",h.title||"(blank / invalid)"],
      ["Mapping candidate",mappingName(h.name)+" · score "+h.score],
      ["Map mode","0x"+h.mode.toString(16).padStart(2,"0").toUpperCase()],
      ["Cartridge type","0x"+h.cartridgeType.toString(16).padStart(2,"0").toUpperCase()],
      ["ROM size code",h.romSizeCode],["RAM size code",h.ramSizeCode],
      ["Region",regionName(h.regionCode)],["Version",h.version],
      ["Reset vector",hex(h.reset)],
      ["Header checksum",hex(h.checksum)],
      ["Checksum complement",hex(h.complement)],
      ["Complement check",report.header.checksumComplementValid?"Pass":"Mismatch"],
      ["Simple byte sum",hex(report.computed.simpleByteSum16)]
    ];
    render(rows);
    statusEl.textContent="Inspection complete. Download the JSON report for reproducible analysis.";
    exportButton.disabled=false;
  } catch(error) {
    statusEl.textContent=error.message;
    render([["Status","Could not inspect this file"]]);
  }
});
exportButton.addEventListener("click",()=>{
  if(!latestReport)return;
  const blob=new Blob([JSON.stringify(latestReport,null,2)],{type:"application/json"});
  const url=URL.createObjectURL(blob);
  const a=document.createElement("a");
  a.href=url;a.download=(fileInput.files?.[0]?.name||"rom")+".analysis.json";
  a.click();URL.revokeObjectURL(url);
});

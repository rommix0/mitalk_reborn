// Check web/mitalk.wasm against the native build: same PHONO2 lines and the
// same 16-bit samples as `mitalk -o`.   node c/web/check.mjs   (from the repo root,
// after make -C c and make -C c web)
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { join } from "node:path";

const exe = process.platform === "win32" ? "c/mitalk.exe" : "c/mitalk";
const { instance } = await WebAssembly.instantiate(readFileSync("c/web/mitalk.wasm"), { Math });
const w = instance.exports;
const lex = readFileSync("data/lexicon.tsv");
const at = w.web_lexicon_buffer(lex.length);
new Uint8Array(w.memory.buffer, at, lex.length).set(lex);
w.web_lexicon(at, lex.length);

const cstr = (p) => { const m = new Uint8Array(w.memory.buffer, p); return new TextDecoder().decode(m.subarray(0, m.indexOf(0))); };

function speak(text, phonemic) {
	const b = new TextEncoder().encode(text);
	new Uint8Array(w.memory.buffer, w.web_text(), b.length + 1).set([...b, 0]);
	const n = w.web_speak(phonemic);
	if (n < 0) throw new Error(cstr(w.web_error()));
	return { pcm: new Int16Array(w.memory.buffer, w.web_pcm(), n).slice(), phono2: cstr(w.web_phono2()) };
}

const cases = [
	["The old man sat in a rocker.", 0],
	["Dr. Smith paid $12.50 on Jan. 5th, 1987; isn't that zyxquorp?", 0],
	["Café naïve résumé: 3:45 p.m., 101 Dalmatians!", 0],
	["F: DH IY C: 'OW LX DD C: MM 'AE NN )N C: SS 'AE DX F: IH NN F: AX C: RR 'AA KK * - ER .", 1],
];
let bad = 0;
for (const [text, phonemic] of cases) {
	const args = phonemic ? ["-p", text] : ["--", text];
	const wav = join(tmpdir(), "mitalk_check.wav");
	execFileSync(exe, ["-o", wav, ...args]);
	const ref = new Int16Array(readFileSync(wav).buffer.slice(44));
	const got = speak(text, phonemic);
	if (!phonemic) {
		const lines = execFileSync(exe, ["--dump-phono2", "--", text], { encoding: "utf8" }).replace(/\r/g, "");
		if (lines !== got.phono2) { bad++; console.log("PHONO2 differs:", text, "\n", lines, "\n", got.phono2); }
	}
	let maxd = 0;
	for (let i = 0; i < ref.length; i++) maxd = Math.max(maxd, Math.abs(ref[i] - got.pcm[i]));
	const ok = ref.length === got.pcm.length && maxd <= 1;
	bad += !ok;
	console.log(ok ? "ok  " : "FAIL", `${got.pcm.length}/${ref.length} samples, max diff ${maxd} LSB:`, text);
}
try { speak("C: XYZ", 1); bad++; } catch (e) { console.log("ok   error message:", e.message.trim()); }
process.exit(bad ? 1 : 0);

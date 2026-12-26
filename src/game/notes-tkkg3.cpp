/* Detektiv Launcher - standalone engine for the TKKG adventure games
 *
 * Contains code derived from ScummVM. ScummVM is the legal property of its
 * developers, whose names are listed in scummvm/COPYRIGHT and scummvm/AUTHORS.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

// Notes for TKKG 3, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "zwillinge", "01a1t", { "Die Masken", "The masks" },
		{ "Die beiden Jademasken zeigen die Zwillinge Hunapu und Xbalanque aus den Sagen der Maya.",
		  "The two jade masks show the twins Hunahpu and Xbalanque from the legends of the Maya." } },
	{ "fundort", "01a1g 01a1h", { "Die Masken", "The masks" },
		{ "Eine Maske hat Karl in der großen Sonnenpyramide von Palenque gefunden. Die andere ist aus Paris geliehen.",
		  "Kevin found one mask in the great sun pyramid of Palenque. The other one is on loan from Paris." } },
	{ "hinterkopf", "01a1v", { "Die Masken", "The masks" },
		{ "Am Hinterkopf haben die Masken eine Ausbuchtung, die wie ein Schlüssel aussieht.",
		  "There is a bulge at the back of the masks that looks like a key." } },
	{ "tatzeit", "01a1n 01a1p", { "Die Masken", "The masks" },
		{ "Am Abend lagen die Masken noch in der Vitrine. Am nächsten Nachmittag waren sie weg.",
		  "In the evening the masks were still in the showcase. The next afternoon they were gone." } },
	{ "zutritt", "01b1e", { "Die Masken", "The masks" },
		{ "Im Museum waren zur Tatzeit der Wärter Riccio und Direktor Thomsen.",
		  "Riccio, the attendant, and curator Thomsen were in the museum when it happened." } },
	{ "heldensage", "30k1x1i", { "Die Masken", "The masks" },
		{ "Die Zwillinge sind Helden aus dem Popol Vuh, der wichtigsten Überlieferung der Maya.",
		  "The twins are heroes of the Popol Vuh, the most important book of the Maya." } },
	{ "wegweiser", "65k1zd", { "Das Museum", "The museum" },
		{ "Das Blatt \"Der Weg in die Freiheit\" ist eine Art Wegweiser der Maya.",
		  "The sheet about the way to freedom is a kind of signpost of the Maya." } },
	{ "riccio-weg", "25t1rbb", { "Das Museum", "The museum" },
		{ "Der Wärter Riccio musste in den letzten Tagen oft Kisten auspacken und konnte den Eingang nicht sehen.",
		  "In the last few days Riccio often had to unpack boxes and could not see the entrance." } },
	{ "besucher", "25g1rbb 25g1rbd", { "Das Museum", "The museum" },
		{ "Im Museum gingen Handwerker, Spediteure und Journalisten ein und aus.",
		  "Workmen, removal men and journalists have been going in and out of the museum." } },
	{ "hoergeraet", "20k11f", { "Das Museum", "The museum" },
		{ "Herr Riccio schaltet sein Hörgerät manchmal aus, weil es piepst.",
		  "Mr Riccio sometimes turns his hearing aid off because it squeaks." } },
	{ "nichtraucher", "20g12d", { "Das Museum", "The museum" },
		{ "Herr Riccio sagt, dass er niemals raucht.",
		  "Mr Riccio says that he never smokes." } },
	{ "sportwagen", "10g1rbc 10g1rbd", { "Das Museum", "The museum" },
		{ "Direktor Thomsen liebt alte italienische Sportwagen. Das ist ein teures Hobby.",
		  "Curator Thomsen loves old Italian sports cars. That is an expensive hobby." } },
	{ "landung", "30t1x1g", { "Das Museum", "The museum" },
		{ "Die Spanier landeten 1541 auf der Insel Cozumel.",
		  "The Spaniards landed on the island of Cozumel in 1541." } },
	{ "papyrossi", "10g1k1b 10g1k1c", { "Die Zigaretten", "The cigarettes" },
		{ "Am Tatort lag eine Papyrossi, eine sehr seltene russische Zigarette mit Knickfilter.",
		  "There was a Papyrossi at the scene of the crime, a very rare Russian cigarette with a hollow filter." } },
	{ "florenti", "10g1k2b 10g1k2c", { "Die Zigaretten", "The cigarettes" },
		{ "Auf Riccios Untertasse lag eine Florenti. Diese Marke gibt es nur in Italien.",
		  "There was a Florenti on Riccio's saucer. This brand is only sold in Italy." } },
	{ "pablo", "02a1b", { "Der Überfall", "The attack" },
		{ "Svenjas neuer Assistent Pablo lag bewusstlos im Museum. Die Masken waren wieder da.",
		  "Svenja's new assistant Pablo was lying in the museum, knocked out. The masks were back." } },
	{ "zwei-maenner", "02a1m 02a1n", { "Der Überfall", "The attack" },
		{ "Pablo hat zwei Männer gehört. Sie wollten bald weg und sprachen von ihrem Meisterstück.",
		  "Pablo heard two men. They wanted to leave soon and talked about their masterpiece." } },
	{ "hose", "02a1t", { "Der Überfall", "The attack" },
		{ "Ein Täter trug eine wild karierte Hose und Turnschuhe, der andere sehr gut geputzte Schuhe.",
		  "One of them wore wildly checked trousers and trainers, the other one very well polished shoes." } },
	{ "koch", "25k2rbc 25k2rbd", { "Der Überfall", "The attack" },
		{ "Im Museum war ein Mann in einer karierten Kochhose. Er sprach mit dem Direktor über das Buffet.",
		  "A man in checked chef's trousers was at the museum. He talked to the curator about the buffet." } },
	{ "serie", "11e21", { "Der Zwillingsräuber", "The twin thief" },
		{ "Ein Dieb stiehlt in aller Welt Kunstwerke, die Zwillinge zeigen. An jedem Tatort liegt eine Papyrossi. Er weiß so viel wie jemand, der im Museum arbeitet.",
		  "A thief steals works of art showing twins all over the world. He always leaves a Papyrossi. He knows as much as somebody who works in a museum." } },
	{ "zimmer", "45t2g", { "Pablo Chilam", "Pablo Chilam" },
		{ "Pablo Chilam wohnt im Hotel Royal in Zimmer 109.",
		  "Pablo Chilam is staying at the Hotel Royal in room 109." } },
	{ "revolver", "50t2j1a", { "Pablo Chilam", "Pablo Chilam" },
		{ "In Pablos Jacke steckt ein Revolver.",
		  "There is a revolver in Pablo's jacket." } },
	{ "interpol", "51t2z1 50t23c", { "Pablo Chilam", "Pablo Chilam" },
		{ "Pablo ist Polizist bei Interpol und jagt den Zwillingsräuber. Niemand darf es wissen, auch Dr. Ackerström nicht.",
		  "Pablo is a policeman from Interpol and is after the twin thief. Nobody may know, not even Dr Ackerstrom." } },
	{ "gips", "60t2ge", { "Die Fälschung", "The fake" },
		{ "Das weiße Pulver an den Köpfen ist Gips.",
		  "The white powder on the heads is plaster." } },
	{ "duplikat", "30k2rcc", { "Die Fälschung", "The fake" },
		{ "Mit Gips kann man ein Duplikat anfertigen.",
		  "You can use plaster to make a copy." } },
	{ "faelschung", "70k2x1g", { "Die Fälschung", "The fake" },
		{ "Dann sind die Köpfe in der Vitrine wohl Fälschungen.",
		  "So the heads in the showcase are probably fakes." } },
	{ "inschrift", "31k2k2", { "Die Fälschung", "The fake" },
		{ "Den Köpfen im Museum fehlt die Inschrift, die auf dem Foto zu sehen ist.",
		  "The heads in the museum do not have the writing that you can see in the photo." } },
	{ "sonne", "85k22", { "Die Fälschung", "The fake" },
		{ "Auf der echten Maske steht: Zwillinge als Augen öffnen Sonne.",
		  "The real mask says: Twins as eyes open sun." } },
	{ "schatz", "72k2m", { "Das alte Buch", "The old book" },
		{ "In der Sonnenpyramide soll ein großer Schatz liegen. Der Weg dorthin führt durch die Sonne.",
		  "There is said to be a big treasure in the sun pyramid. The way to it leads through the sun." } },
	{ "mann", "82k2pa", { "Das alte Buch", "The old book" },
		{ "Ein Mann, der eine Papyrossi geraucht hat, fragte in der Bibliothek nach dem alten spanischen Buch.",
		  "A man who smoked a Papyrossi asked for the old Spanish book in the library." } },
	{ "ausgeliehen", "82k2pe", { "Das alte Buch", "The old book" },
		{ "Frau Sommer hat ihm verraten, dass Professor Vierstein das Buch hat.",
		  "Mrs Sommer let slip that Professor Fourstone has the book." } },
	{ "verschwunden", "70k2x2a", { "Das alte Buch", "The old book" },
		{ "Das alte spanische Buch ist aus dem Büro von Professor Vierstein verschwunden.",
		  "The old Spanish book has disappeared from Professor Fourstone's office." } },
	{ "lippenstift", "80g2za", { "Das alte Buch", "The old book" },
		{ "Der Stummel mit Lippenstift bei Professor Vierstein ist von Frau Sommer.",
		  "The cigarette end with lipstick in Professor Fourstone's office is Mrs Sommer's." } },
	{ "igel", "23g2k1", { "Thomsens Kammer", "The store room" },
		{ "Die Igel sitzen in der Kammer von Direktor Thomsen. Nur er hat einen Schlüssel.",
		  "The hedgehogs are in curator Thomsen's store room. Only he has a key." } },
	{ "beute", "23t2k2", { "Thomsens Kammer", "The store room" },
		{ "In der Kammer liegt die Beute. Thomsen ist der Zwillingsdieb.",
		  "The loot is in the store room. Thomsen is the twin thief." } },
	{ "hubschrauber", "91a3sb", { "Mexiko", "Mexico" },
		{ "Ihr habt den Schlüssel des Hubschraubers. Ohne ihn kommen die Diebe nicht weg.",
		  "You have the key of the helicopter. Without it the thieves cannot get away." } }
};

const NoteTable kNotes3 = { kNotes, ARRAYSIZE(kNotes) };

}

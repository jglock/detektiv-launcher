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

// Notes for TKKG 8, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "muenzen", "0014", { "Das Rätsel", "The riddle" },
		{ "Für das Erbe des Kapitäns braucht ihr drei Münzen.",
		  "You need three coins for the captain's legacy." } },
	{ "erste", "0015", { "Das Rätsel", "The riddle" },
		{ "\"Eine hält die Faust des Affen, Alexander ohne Schmach.\"",
		  "\"One is held in monkey's fist, for Alexander, no disgrace.\"" } },
	{ "zweite", "0016", { "Das Rätsel", "The riddle" },
		{ "\"Eine folgt mit kurzem Straffen, wo mein Dankgebet ich sprach.\"",
		  "\"Another's there when you pull taut, where my prayer of thanks found grace.\"" } },
	{ "dritte", "0017", { "Das Rätsel", "The riddle" },
		{ "\"Eine ruht im lichten Turme, bis du, Riese, sie befreist.\"",
		  "\"One coin's in a tower of light until it's freed by giant you.\"" } },
	{ "affenfaust", "0390", { "Das Rätsel", "The riddle" },
		{ "Die Affenfaust ist ein Seemannsknoten.",
		  "Monkey's fist is the name of a seaman's knot." } },
	{ "knoten", "0448b", { "Das Rätsel", "The riddle" },
		{ "Alexander der Große hat einen Knoten einfach mit dem Schwert durchschlagen.",
		  "Alexander the Great simply cut through a knot with his sword." } },
	{ "riese", "1002 1003", { "Das Rätsel", "The riddle" },
		{ "Der lichte Turm ist ein Leuchtturm. Auf dem Minigolfplatz ist jeder ein Riese.",
		  "The tower of light is a lighthouse. On a crazy golf course everybody is a giant." } },
	{ "schiffbruch", "0777 0777a", { "Kapitän Behring", "Captain Baring" },
		{ "Sein Schiff Bernadette ging unter, und nur er wurde gerettet. Danach trank er keinen Alkohol mehr.",
		  "His ship Bernadette went down and only he was saved. After that he never drank alcohol again." } },
	{ "beten", "0588a", { "Kapitän Behring", "Captain Baring" },
		{ "Nach dem Schiffbruch ging er vor jeder Entscheidung beten.",
		  "After the shipwreck he went to pray before every decision." } },
	{ "kapelle", "0279a", { "Kapitän Behring", "Captain Baring" },
		{ "Er mochte die Kapelle von Pfarrer Titian. Dort liegt er auch begraben.",
		  "He was fond of Mr Titian's chapel. He is buried there too." } },
	{ "milchbar", "0281", { "Kapitän Behring", "Captain Baring" },
		{ "Er war an der Milchbar \"Zum bekehrten Seemann\" beteiligt.",
		  "He had a share in the Sailor's Return milk bar." } },
	{ "schmuggel", "0419a 0426", { "Kapitän Behring", "Captain Baring" },
		{ "Im Frachtraum lag Schmuggelware von geschützten Tieren. Krabbe war sein Partner dabei.",
		  "There were smuggled goods made from protected animals in the hold. Mr Crabbe was his partner." } },
	{ "tauchen", "0484a", { "Kapitän Behring", "Captain Baring" },
		{ "Er fuhr mit einer Yacht auf den See hinaus und tauchte dort.",
		  "He used to go out on the lake in a yacht and dive there." } },
	{ "partner", "0566", { "Gustav Krabbe", "Gerald Crabbe" },
		{ "Krabbe ist früher mit Kapitän Behring zur See gefahren.",
		  "Mr Crabbe used to go to sea with Captain Baring." } },
	{ "glocke", "0480", { "Gustav Krabbe", "Gerald Crabbe" },
		{ "Er hat Tim an der Kapelle das Glöckchen abgenommen.",
		  "He took the bell from Tiger at the chapel." } },
	{ "ueberfall", "0299", { "Gustav Krabbe", "Gerald Crabbe" },
		{ "Er hat Frau Seidlitz gefesselt und die Schmuggelware weggeschafft.",
		  "He tied up Miss Sadler and took the smuggled goods away." } },
	{ "handel", "0618b", { "Gustav Krabbe", "Gerald Crabbe" },
		{ "Für eine Schatzkarte will er das Glöckchen zurückgeben.",
		  "He will give the bell back in return for a treasure map." } },
	{ "schablone", "0797", { "Die Reporter", "The reporters" },
		{ "Die beiden haben die Schablone gefunden, die ihr verloren habt.",
		  "The two of them found the overlay that you lost." } },
	{ "falsch", "1094", { "Die Reporter", "The reporters" },
		{ "Die Redaktion ist nur Tarnung. Sie sind gar keine Reporter.",
		  "The magazine office is only a front. They are not reporters at all." } },
	{ "namen", "1097", { "Die Reporter", "The reporters" },
		{ "Sie haben zweierlei Ausweise und sind Betrüger auf Reisen.",
		  "They have two sets of identity cards and are travelling con artists." } },
	{ "kantine", "1025", { "Die Reporter", "The reporters" },
		{ "Sie sitzen in der Kantine und haben die Schablone dabei.",
		  "They are sitting in the canteen and have got the overlay with them." } },
	{ "dieb", "0301", { "Malek Daus", "Malik Douse" },
		{ "Malek hat euch am Schiff die Landkarte gestohlen.",
		  "Malik stole the map from you by the ship." } },
	{ "aeffchen", "0912a", { "Malek Daus", "Malik Douse" },
		{ "Ein Äffchen lässt seine Beute nicht los, auch wenn seine Faust dann feststeckt.",
		  "A monkey will not let go of its loot, even if its fist gets stuck." } },
	{ "falle", "0725", { "Malek Daus", "Malik Douse" },
		{ "Karl hat ihm erzählt, dass im Leuchtturm noch etwas versteckt ist.",
		  "Kevin told him that something else is hidden in the lighthouse." } },
	{ "besitzer", "0597 0597a", { "Die Yacht Pepita", "The yacht Pepita" },
		{ "Die Yacht gehört Robbys Patenonkel. Sie fährt sogar bei Nebel.",
		  "The yacht belongs to Robbie's godfather. It can even go out in fog." } },
	{ "schluessel", "0899a", { "Die Yacht Pepita", "The yacht Pepita" },
		{ "Robby leiht euch die Yacht und legt den Schlüssel auf die Theke.",
		  "Robbie is lending you the yacht and has left the key on the bar." } },
	{ "computer", "1107", { "Die Yacht Pepita", "The yacht Pepita" },
		{ "Der Computer an Bord warnt euch vor anderen Booten.",
		  "The computer on board warns you about other boats." } },
	{ "kirchturm", "1109", { "Die Yacht Pepita", "The yacht Pepita" },
		{ "Haltet Ausschau nach einem Kirchturm, der aus dem Wasser ragt.",
		  "Look out for a church steeple sticking out of the water." } },
	{ "geburtsort", "0498", { "Elversbingen", "Elvesbury" },
		{ "Kapitän Behring wurde in Elversbingen getauft. Das Dorf gibt es nicht mehr.",
		  "Captain Baring was christened in Elvesbury. The village no longer exists." } },
	{ "stausee", "0500 0500a", { "Elversbingen", "Elvesbury" },
		{ "Das Dorf wurde für einen Stausee geflutet. Heute liegt es unter unserem See.",
		  "The village was flooded for a reservoir. Today it lies below our lake." } },
	{ "karten", "0152", { "Elversbingen", "Elvesbury" },
		{ "Landkarte und Seekarte zeigen dieselbe Gegend. Dazwischen liegen 50 Jahre.",
		  "The map and the sea chart show the same place, fifty years apart." } },
	{ "kirchenglocke", "0489 0489a", { "Elversbingen", "Elvesbury" },
		{ "Das Glöckchen ist ein Andenken an die Kirchenglocke von Elversbingen.",
		  "The little bell is a souvenir of the church bell of Elvesbury." } },
	{ "moyet", "0088 0088a", { "Der Schatz", "The treasure" },
		{ "Die drei Münzen sind aus Gold und heißen Moyet.",
		  "The three coins are made of gold and are called Moyets." } },
	{ "piratin", "1099 1099a", { "Der Schatz", "The treasure" },
		{ "Die Piratin Bernadette de Moyet ließ sie aus geraubtem Gold prägen.",
		  "The pirate Bernadette de Moyet had them made from stolen gold." } },
	{ "liebe", "0488", { "Der Schatz", "The treasure" },
		{ "Bernadette war die erste große Liebe des Kapitäns.",
		  "Bernadette was the captain's first great love." } },
	{ "symbole", "0823 0823a", { "Der Schatz", "The treasure" },
		{ "Auf der Schablone stehen drei Gesichter für Ankerverbot, Hafen und Rettungsstation.",
		  "Three kobold faces on the overlay stand for no anchoring, marina and rescue station." } }
};

const NoteTable kNotes8 = { kNotes, ARRAYSIZE(kNotes) };

}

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

// Notes for TKKG 7, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "behauptung", "0008a 0008b", { "Günther Klee", "Jeffrey Clover" },
		{ "Günther Klee sagt im Fernsehen, er habe einen Brandstifter beobachtet, und beschreibt ihn genau.",
		  "Jeffrey Clover says on television that he saw an arsonist, and describes him in detail." } },
	{ "tipp", "0090 0090a", { "Günther Klee", "Jeffrey Clover" },
		{ "Der Tipp, der zur Festnahme führte, kam von Klee. Beweise gegen den Mann gibt es nicht.",
		  "The tip that led to the arrest came from Mr Clover. There is no evidence against the man." } },
	{ "hoeheres", "0766a", { "Günther Klee", "Jeffrey Clover" },
		{ "Klee fühlt sich zu Höherem berufen.",
		  "Mr Clover feels that he is called to higher things." } },
	{ "laube", "0030", { "Günther Klee", "Jeffrey Clover" },
		{ "Klees Gartenlaube ist abgebrannt. Der Festgenommene saß da beim Verhör und kann es nicht gewesen sein.",
		  "Mr Clover's summer house has burnt down. The arrested man was being questioned then, so it was not him." } },
	{ "weggang", "0791", { "Günther Klee", "Jeffrey Clover" },
		{ "Kurz vor dem Brand hat Herr Achter gesehen, wie Klee weggegangen ist.",
		  "Just before the fire Mr Diplock saw Mr Clover leaving." } },
	{ "feuerzeug", "0787", { "Günther Klee", "Jeffrey Clover" },
		{ "Klee hat sein Feuerzeug, eine kleine Pistole, zu Herrn Achter über den Zaun geworfen. Er hat die Laube selbst angezündet.",
		  "Mr Clover threw his lighter, a little gun, over Mr Diplock's fence. He set fire to the summer house himself." } },
	{ "kranz", "0484 0484b", { "Marlene Süßholz", "Felicity Sweetwood" },
		{ "Es brannte eine Stunde, nachdem Frau Süßholz gegangen war. Schuld soll ihr Adventskranz sein.",
		  "The fire started an hour after Mrs Sweetwood had left. Her Advent wreath is said to be the cause." } },
	{ "kerze", "0563", { "Marlene Süßholz", "Felicity Sweetwood" },
		{ "Eine Kerze und Benzin: Der Brand in der Wohnung sieht nach Absicht aus.",
		  "A candle and petrol: the fire in the flat looks as if it was started on purpose." } },
	{ "geputzt", "0555", { "Marlene Süßholz", "Felicity Sweetwood" },
		{ "Jemand hat in der Wohnung sauber gemacht und Spuren beseitigt.",
		  "Somebody has cleaned the flat and got rid of the evidence." } },
	{ "geld", "0537", { "Marlene Süßholz", "Felicity Sweetwood" },
		{ "Frau Süßholz hat viel Geld und einen Anlageberater, der ihr Komplimente macht.",
		  "Mrs Sweetwood has a lot of money and a stockbroker who pays her compliments." } },
	{ "ueberwiesen", "0569", { "Marlene Süßholz", "Felicity Sweetwood" },
		{ "Sie hat ihr ganzes Geld der Vereinigung überwiesen.",
		  "She has transferred all her money to the organisation." } },
	{ "linse", "0594 0595 0596", { "Klingsporn", "Mr Ringworm" },
		{ "Bei Klingsporn stand eine Linse am Fenster, genau gegenüber vom Styropor. Die Sonne hat es angezündet.",
		  "At Mr Ringworm's there was a lens at the window, right opposite the polystyrene. The sun set it alight." } },
	{ "weg", "0599", { "Klingsporn", "Mr Ringworm" },
		{ "Kurz darauf war die Linse verschwunden.",
		  "Shortly afterwards the lens had gone." } },
	{ "versicherung", "0680b", { "Klingsporn", "Mr Ringworm" },
		{ "Klingsporn bekommt viel Geld von der Versicherung.",
		  "Mr Ringworm is getting a lot of money from the insurance." } },
	{ "spiegel", "0672 0672a 0672b", { "Klingsporn", "Mr Ringworm" },
		{ "Die kleine Sarah hat ihn verkleidet wie einen Mönch vor dem Spiegel gesehen. Er sagte immer das Gleiche.",
		  "Little Sarah saw him in front of the mirror, dressed up like a monk. He kept saying the same thing." } },
	{ "police", "0684", { "Klingsporn", "Mr Ringworm" },
		{ "Er hat eine Feuerversicherung abgeschlossen. Das Geld bekommt aber jemand, der sich Phönix nennt.",
		  "He took out fire insurance. But the money goes to somebody called Phoenix." } },
	{ "geschichte", "0705a 0705b", { "Die Spukruine", "The haunted house" },
		{ "In dem Haus soll Böses geschehen sein. Die Besitzer sind Hals über Kopf verschwunden, seitdem steht es leer.",
		  "Something evil is said to have happened in the house. The owners left in a hurry, and it has been empty ever since." } },
	{ "dohlen", "0916 0916a", { "Die Spukruine", "The haunted house" },
		{ "Dohlen heißen auch Feuervögel, weil sie glühende Zigarettenkippen in ihr Nest tragen.",
		  "Jackdaws are also called firebirds because they carry glowing cigarette ends to their nests." } },
	{ "nest", "0853", { "Die Spukruine", "The haunted house" },
		{ "Der Brand in der Ruine war keine Brandstiftung. Ein Dohlennest hat Feuer gefangen.",
		  "The fire in the ruin was not arson. A jackdaw's nest caught fire." } },
	{ "leugnet", "0206", { "Franz Höllwart", "Frank Truscombe" },
		{ "Der Feuerwehrmann Höllwart will von Brandstiftung nichts wissen.",
		  "The fireman, Mr Truscombe, does not want to hear anything about arson." } },
	{ "eltern", "0291", { "Franz Höllwart", "Frank Truscombe" },
		{ "Seine Eltern sind bei einem Verkehrsunfall ums Leben gekommen. Das hat ihn sehr mitgenommen.",
		  "His parents were killed in a road accident. He took it very badly." } },
	{ "vertuscht", "0234 0235", { "Franz Höllwart", "Frank Truscombe" },
		{ "Höllwart lässt Beweise verschwinden, im Auftrag eines Fremden, den er Hoheit nennt.",
		  "Mr Truscombe is getting rid of evidence for a stranger he calls Your Grace." } },
	{ "drohung", "0240", { "Franz Höllwart", "Frank Truscombe" },
		{ "Der Fremde weiß, wo Klößchen wohnt, und droht mit einem weiteren Brand.",
		  "The stranger knows where Basil lives and is threatening another fire." } },
	{ "zeichen", "0340 0341", { "Franz Höllwart", "Frank Truscombe" },
		{ "Auch Höllwart trägt das Zeichen am Arm.",
		  "Mr Truscombe has the sign on his arm too." } },
	{ "kapelle", "0010a", { "Benedikt Funke", "Benedict Spark" },
		{ "Der Mann, den Klee beschreibt, war gestern noch bei der Kapelle.",
		  "The man Mr Clover describes was at the chapel only yesterday." } },
	{ "verwirrt", "0074a", { "Benedikt Funke", "Benedict Spark" },
		{ "Der Festgenommene ist verwirrt und kann nicht befragt werden.",
		  "The arrested man is confused and cannot be questioned." } },
	{ "akte", "0165 0165a", { "Benedikt Funke", "Benedict Spark" },
		{ "Er heißt Benedikt Funke und saß fünf Jahre wegen Brandstiftung und fahrlässiger Tötung.",
		  "His name is Benedict Spark. He spent five years in prison for arson and manslaughter." } },
	{ "gezeichnet", "1001", { "Benedikt Funke", "Benedict Spark" },
		{ "Er trägt das Zeichen des Phönix und warnt euch, nicht den gleichen Fehler zu machen wie er.",
		  "He has the sign of the Phoenix and warns you not to make the same mistake as he did." } },
	{ "haus", "1010a 1011", { "Benedikt Funke", "Benedict Spark" },
		{ "Er zündete sein eigenes Haus an, um beim Phönix aufgenommen zu werden.",
		  "He set fire to his own house so that the Phoenix would take him in." } },
	{ "tochter", "1012 1014", { "Benedikt Funke", "Benedict Spark" },
		{ "Seine Tochter Ines kam dabei um. Seitdem will er andere warnen.",
		  "His daughter Ines died in the fire. Ever since, he has wanted to warn others." } },
	{ "sage", "0898a", { "Der Phönix", "The Phoenix" },
		{ "Der Phönix ist ein Vogel aus der Sage. Er verbrennt sich selbst und steht verjüngt aus der Asche auf.",
		  "The phoenix is a bird from legend. It burns itself to death and rises from the ashes, young again." } },
	{ "verein", "1010", { "Der Phönix", "The Phoenix" },
		{ "Der Anführer der Vereinigung nennt sich Phönix und zeigt nie sein Gesicht.",
		  "The leader of the organisation calls himself Phoenix and never shows his face." } },
	{ "rauchmelder", "1020", { "Der Phönix", "The Phoenix" },
		{ "Das Gitter im Schloss öffnet sich, wenn der Rauchmelder Feuer bemerkt.",
		  "The portcullis in the castle opens when the smoke detector senses fire." } },
	{ "villa", "1041a", { "Der Phönix", "The Phoenix" },
		{ "Der Phönix will selbst die Villa Sauerlich anzünden.",
		  "The Phoenix means to set fire to the Sowerby house himself." } },
	{ "name", "0185", { "Der Phönix", "The Phoenix" },
		{ "Der Phönix ist Ferdinand von Thun und Lasses vom Schloss Hohenblaublüten.",
		  "The Phoenix is Lord Pemberton of Castle Blueblood." } },
	{ "augen", "0652b 0652c", { "Der Mann im Auto", "The man in the car" },
		{ "Sarah sah in einem schicken Auto einen blassen Mann. Er kniff die Augen zu und hatte dicke Tränensäcke.",
		  "Sarah saw a pale man in a fancy car. He screwed up his eyes and had big bags under them." } },
	{ "gesicht", "0797b", { "Der Mann im Auto", "The man in the car" },
		{ "Herr Achter sah ein ovales Gesicht mit einem vollen Oberlippenbart.",
		  "Mr Diplock saw an oval face with a full moustache." } },
	{ "nase", "0904b", { "Der Mann im Auto", "The man in the car" },
		{ "Pfarrer Titian ist die feine, schmale Nase des Mannes aufgefallen.",
		  "Mr Titian noticed the man's fine, narrow nose." } },
	{ "haare", "0539b", { "Der Mann im Auto", "The man in the car" },
		{ "Die Hauswartsfrau sah einen Schädel mit sehr wenigen blonden Haaren.",
		  "The concierge saw a head with very little fair hair." } }
};

const NoteTable kNotes7 = { kNotes, ARRAYSIZE(kNotes) };

}

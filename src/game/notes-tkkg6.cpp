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

// Notes for TKKG 6, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "blueten", "0002b 0003", { "Der Fall", "The case" },
		{ "Karls Ersparnisse sind falsch. Die Hunderter hat er gerade erst in der Bank bekommen.",
		  "Kevin's savings are forged. He had only just been given the fifties at the bank." } },
	{ "belohnung", "0012 0014", { "Der Fall", "The case" },
		{ "Überall tauchen falsche Hunderter auf. Die Polizei tappt im Dunkeln, es gibt eine hohe Belohnung.",
		  "Forged fifties are turning up everywhere. The police are in the dark, and there is a big reward." } },
	{ "schnabel", "0012", { "Der Fall", "The case" },
		{ "Verdächtigt wurde Gerda Schnabel, eine ehemalige Revuetänzerin. Man konnte ihr nichts nachweisen.",
		  "Gertie Beak, a former dancer, was suspected. Nothing could be proved against her." } },
	{ "wohnt", "0622", { "Der Fall", "The case" },
		{ "Gerda Schnabel wohnt im Hotel Splendid. Ihr Name steht im Anmeldebuch.",
		  "Gertie Beak is staying at the Hotel Splendid. Her name is in the register." } },
	{ "kasse", "0078b", { "Die Bank", "The bank" },
		{ "Der Kassierer Schönbier behauptet, dass er jeden Schein vorher prüft.",
		  "The cashier Mr Godber says that he checks every note first." } },
	{ "klatsch", "0110c 0112", { "Die Bank", "The bank" },
		{ "Schönbier hat einen dicken Wagen und eine Freundin mit echtem Schmuck. Von seinem Gehalt geht das kaum.",
		  "Mr Godber has a big car and a girlfriend with real jewellery. He can hardly pay for that out of his wages." } },
	{ "telefon", "0113", { "Die Bank", "The bank" },
		{ "Am Telefon drängte Schönbier einen Mann namens Santorini, endlich fertig zu werden.",
		  "On the telephone Mr Godber urged a man called Santorini to get finished at last." } },
	{ "verlobte", "0285a 0285b", { "Die Bank", "The bank" },
		{ "Schönbier lässt bei Santorini ein Bild seiner Verlobten malen, als Geburtstagsgeschenk.",
		  "Mr Godber is having Santorini paint a picture of his fiancée as a birthday present." } },
	{ "schwarz", "0208", { "Der Copyshop", "The copy shop" },
		{ "Neue Farbkopierer haben eine Sperre. Wo ein Geldschein liegt, wird die Kopie schwarz.",
		  "New colour copiers have a lock. Where there is a banknote, the copy turns out black." } },
	{ "alt", "0209", { "Der Copyshop", "The copy shop" },
		{ "Im Hinterzimmer steht noch ein altes Gerät ohne diese Sperre.",
		  "There is still an old machine without this lock in the back room." } },
	{ "diskette", "0154b", { "Der Copyshop", "The copy shop" },
		{ "Wer eine Diskette mit einer Datei mitbringt, bekommt sie im Copyshop gedruckt.",
		  "If you bring a disk with a file, the copy shop will print it for you." } },
	{ "hausverbot", "0212 0140", { "Der Copyshop", "The copy shop" },
		{ "Klößchen wollte einen Geldschein kopieren und hat jetzt Hausverbot.",
		  "Basil tried to copy a banknote and is now banned from the shop." } },
	{ "karte", "0233", { "Der Copyshop", "The copy shop" },
		{ "Unter dem alten Kopierer lag eine Einladung zur Ausstellung \"Alles unecht\".",
		  "There was an invitation to an exhibition called \"Fakes Galore\" in the old copier." } },
	{ "tag", "0731a 0751b", { "Echtes Geld", "Real money" },
		{ "Die staatliche Druckerei hat einen Tag der offenen Tür. In der Zeitung war ein Gutschein dafür.",
		  "The State Printing Works, or National Mint, is having an open day. There was a voucher for it in the newspaper." } },
	{ "zeichen", "0503 0114", { "Echtes Geld", "Real money" },
		{ "Das Wasserzeichen sieht man gegen das Licht und unter der UV-Lampe.",
		  "You can see the watermark against the light and under a UV lamp." } },
	{ "metall", "0495", { "Echtes Geld", "Real money" },
		{ "Den Metallstreifen kann man nicht einfach kopieren oder drucken.",
		  "The metal strip cannot simply be copied or printed." } },
	{ "hologramm", "0498", { "Echtes Geld", "Real money" },
		{ "Ein Hologramm ist teuer. Es ist deshalb nur auf den größeren Scheinen.",
		  "A hologram is expensive. That is why it is only on the larger notes." } },
	{ "druckstock", "0501", { "Echtes Geld", "Real money" },
		{ "Geldscheine werden mit einem Druckstock gedruckt. Das spürt man, und eine Farbkopie hat das nie.",
		  "Banknotes are printed with a printing plate. This gives them a texture that a colour copy never has." } },
	{ "maler", "0335a 0266b", { "Mario Santorini", "Mario Santorini" },
		{ "Santorini kopiert berühmte Gemälde. Druckvorlagen für Geld könnte er vielleicht auch machen.",
		  "Santorini copies famous paintings. Perhaps he could make printing plates for money too." } },
	{ "euro", "0356", { "Mario Santorini", "Mario Santorini" },
		{ "Er hat Entwürfe für die neuen Euroscheine gezeichnet, aber nicht gewonnen.",
		  "He drew designs for the new euro notes, but he did not win." } },
	{ "freund", "0396 0404", { "Mario Santorini", "Mario Santorini" },
		{ "Im Gästebuch der Galerie gratuliert Dr. Georg Münzer seinem lieben Freund Mario.",
		  "In the gallery's guest book Dr George Spear congratulates his dear friend Mario." } },
	{ "plakat", "0345a 0345b", { "Mario Santorini", "Mario Santorini" },
		{ "Santorini kennt Gerda Schnabel. Sie haben früher für dasselbe Varieté gearbeitet.",
		  "Santorini knows Gertie Beak. They used to work for the same variety show." } },
	{ "warnung", "0319", { "Mario Santorini", "Mario Santorini" },
		{ "Santorini beruhigt Gerda am Telefon: Niemand könne ihnen etwas nachweisen.",
		  "Santorini calms Gertie down on the telephone. He says nobody can prove anything against them." } },
	{ "direktor", "0459a", { "Dr. Münzer", "Dr Spear" },
		{ "Dr. Georg Münzer leitet die staatliche Druckerei.",
		  "Dr George Spear is the director of the State Printing Works." } },
	{ "drucker", "0509a 0527a", { "Dr. Münzer", "Dr Spear" },
		{ "Münzer hat Drucker gelernt. In seinem Büro hängt sein Gesellenbrief mit dem Namen Präger.",
		  "Dr Spear trained as a printer. The certificate in his office has the name Stamper on it." } },
	{ "tiefdruck", "0511a", { "Dr. Münzer", "Dr Spear" },
		{ "Für gute Fälschungen braucht man eine Tiefdruckmaschine.",
		  "You need a special printing press to make good forgeries." } },
	{ "besuch", "0593b 0664b", { "Dr. Münzer", "Dr Spear" },
		{ "Gerda Schnabel bekommt im Hotel heimlich Besuch. Es ist Dr. Münzer.",
		  "Gertie Beak has a secret visitor at the hotel. It is Dr Spear." } },
	{ "tour", "0536", { "Dr. Münzer", "Dr Spear" },
		{ "In Münzers Büro lag der Tourneeplan eines Varietés. Er will nicht wissen, woher er kommt.",
		  "The tour itinerary of a variety show was in Dr Spear's office. He claims not to know where it came from." } },
	{ "praeger", "0197a 0197b", { "Die alte Druckerei", "The old printer's" },
		{ "Der alte Präger hatte eine Druckerei. Als der Copyshop aufmachte, musste er aufgeben.",
		  "Old Mr Stamper had a printer's. He had to give up when the copy shop opened." } },
	{ "neffe", "0934 0948b", { "Die alte Druckerei", "The old printer's" },
		{ "Dr. Münzer ist Prägers Neffe und war sein Lehrling.",
		  "Dr Spear is Mr Stamper's nephew and used to be his apprentice." } },
	{ "allein", "0985b 0997b", { "Die alte Druckerei", "The old printer's" },
		{ "Präger sagt, er würde die Maschine hören. Seinen Neffen hat er dort lange nicht gesehen.",
		  "Mr Stamper says he would hear the machine. He has not seen his nephew there for a long time." } },
	{ "farbe", "1008a 1009", { "Die alte Druckerei", "The old printer's" },
		{ "An der Maschine war frische Farbe. Jemand hat sie heimlich benutzt.",
		  "There was fresh ink on the press. Somebody has used it in secret." } },
	{ "spur", "0044a 0044b", { "Das Varieté", "The theatre" },
		{ "Der Tourneeplan passt genau zu den Städten mit Falschgeld. Heute tritt das Varieté im Gloria auf.",
		  "The tour itinerary matches the towns with forged money exactly. Today the show is at the Gloria Theatre." } },
	{ "presse", "0777c 1021", { "Das Varieté", "The theatre" },
		{ "Mit Tims Presseausweis kommt man als Reporter der Schülerzeitung hinein.",
		  "With Tiger's press pass you can get in as a reporter for the school magazine." } },
	{ "luke", "1076 1077", { "Das Varieté", "The theatre" },
		{ "Im Dach ist eine Entlüftungsklappe. Dort soll Tim den Weg versperren.",
		  "There is a ventilation skylight in the roof. Tiger is to block the way there." } },
	{ "licht", "1080", { "Das Varieté", "The theatre" },
		{ "Karl übernimmt die Beleuchtung. Von dort hat man den besten Überblick.",
		  "Kevin takes the lighting. You have the best view from there." } },
	{ "ausgang", "1082 1083", { "Das Varieté", "The theatre" },
		{ "Neben der Bühne geht es am schnellsten hinaus. Dort passt Gaby auf.",
		  "The quickest way out is beside the stage. Katie is on guard there." } }
};

const NoteTable kNotes6 = { kNotes, ARRAYSIZE(kNotes) };

}

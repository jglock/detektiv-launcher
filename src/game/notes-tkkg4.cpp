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

// Notes for TKKG 4, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "gesund", "01a11k 01a11m", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Die alte Eiche bei der Villa Drachenkralle wurde gefällt, obwohl sie gesund war.",
		  "The old oak near Dragonclaw Manor was felled although it was healthy." } },
	{ "feuerzeug", "76t1kf", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Bei der Eiche lag ein Feuerzeug mit den Buchstaben S.N.",
		  "A lighter with the letters S.N. was lying near the oak." } },
	{ "denkmal", "76t1p 20k1rbc", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Die Eiche war ein Naturdenkmal und stand unter Schutz.",
		  "The oak was a natural monument and was protected." } },
	{ "strafe", "20k1rae", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Wer so einen Baum fällt, zahlt höchstens eine Geldstrafe.",
		  "Whoever fells a tree like that only has to pay a fine." } },
	{ "trick", "20k1raf 20g1rad", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Ohne den Baum ist der Weg für eine Baugenehmigung frei. Mancher fällt ihn genau deshalb.",
		  "Without the tree, nothing stops planning permission any more. Some people fell trees for exactly that reason." } },
	{ "sam", "65g1kfd 65g1kfe", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Das Feuerzeug gehört Sam Norton, einem Kanadier.",
		  "The lighter belongs to Sam Norton, a Canadian." } },
	{ "bierdeckel", "31t1kd", { "Die Friedenseiche", "The Oak of Peace" },
		{ "In Axels Muskeltreff lag ein Bierdeckel mit dem Namen und der Nummer von Sam Norton.",
		  "In Axel's gym there was a beer mat with Sam Norton's name and number on it." } },
	{ "tinte", "65g1kdb 65g1kdf", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Die Wirtin hat Sams Nummer auf den Bierdeckel geschrieben, mit lila Tinte.",
		  "The landlady wrote Sam's number on the beer mat, in purple ink." } },
	{ "unbekannter", "65g1kde 65g1kdi", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Ein Mann in schwarzer Motorradkluft suchte jemanden, der Bäume fällt. Sein schwarzer Helm hatte einen roten Streifen.",
		  "A man in black motorbike gear was looking for somebody to fell a tree. His black helmet had a red stripe." } },
	{ "helm", "35t1hc 35t1he", { "Die Friedenseiche", "The Oak of Peace" },
		{ "So ein Helm gehört Axel Gradiva.",
		  "Axel Gradiva owns a helmet like that." } },
	{ "bussgeld", "03a21c 03a21l", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Axel hat alles zugegeben und eine Geldstrafe bezahlt.",
		  "Axel admitted everything and paid a fine." } },
	{ "neubau", "03a21r 35k2rbb", { "Die Friedenseiche", "The Oak of Peace" },
		{ "Axel will statt der Villa ein großes Sportcenter am See bauen.",
		  "Axel wants to build a big sports centre by the lake instead of the villa." } },
	{ "altersheim", "01a11q", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Die alte Frau Gradiva lebt seit sechs Wochen im Altersheim.",
		  "Old Mrs Gradiva has been living in an old people's home for six weeks." } },
	{ "entfuehrung", "50t1rba 50t1rbd", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Der kleine Eric Gradiva wurde entführt. Sein Vater zahlte das Lösegeld, aber Eric kam nie zurück.",
		  "Little Eric Gradiva was kidnapped. His father paid the ransom, but Eric never came back." } },
	{ "beatrice", "50g2raa 50g2rae", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Beatrice, die erste Frau Gradiva, starb 1959 bei Erics Geburt.",
		  "Beatrice, the first Mrs Gradiva, died in 1959 when Eric was born." } },
	{ "vera", "50g2rbb 50g2rbf", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Der alte Gradiva heiratete dann Vera, seine Haushälterin. 1961 kam ihr Sohn Axel zur Welt.",
		  "Then old Mr Gradiva married Vera, his housekeeper. Their son Axel was born in 1961." } },
	{ "streit", "41e21c", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Axel drängt seine Mutter, ihm das Haus zu überschreiben.",
		  "Axel is urging his mother to sign the house over to him." } },
	{ "testament", "50k2rag 50k2rai", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Taucht Eric wieder auf, erbt er nach dem Tod von Frau Gradiva das Haus. So steht es im Testament.",
		  "If Eric turns up again, he will inherit the house after Mrs Gradiva's death. That is what the will says." } },
	{ "wiederkommt", "41e22c 41e22i", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Frau Gradiva hat Angst, dass jemand wiederkommt.",
		  "Mrs Gradiva is afraid that somebody will come back." } },
	{ "palm", "50g2kec 50t2kec", { "Die Familie Gradiva", "The Gradiva family" },
		{ "Die Kleidermarke Palm gehörte dem alten Gradiva.",
		  "The clothes brand Palm belonged to old Mr Gradiva." } },
	{ "etikett", "87k2ke", { "Das Findelkind", "The foundling" },
		{ "In der Villa liegen viele Etiketten der Marke Palm.",
		  "There are lots of labels of the brand Palm in the villa." } },
	{ "ausgesetzt", "10w2kee 10w2kei", { "Das Findelkind", "The foundling" },
		{ "Frau Peper arbeitete früher im Waisenhaus. Dort wurde ein kleiner Junge ausgesetzt.",
		  "Mrs Peper used to work in an orphanage. A little boy was abandoned there." } },
	{ "kleidung", "10w2kej", { "Das Findelkind", "The foundling" },
		{ "Der Junge trug ganz neue, teure Kleidung von Palm.",
		  "The boy was wearing brand-new, expensive clothes by Palm." } },
	{ "stefan", "10w2kem", { "Das Findelkind", "The foundling" },
		{ "Im Waisenhaus bekam der Junge den Namen Stefan.",
		  "At the orphanage the boy was given the name Stephen." } },
	{ "zeitpunkt", "10g2rad", { "Das Findelkind", "The foundling" },
		{ "Stefan wurde Anfang Juni 1961 gefunden.",
		  "Stephen was found at the beginning of June 1961." } },
	{ "foto", "11e2f4", { "Das Findelkind", "The foundling" },
		{ "Frau Peper hat ein Foto vom kleinen Stefan.",
		  "Mrs Peper has a photo of little Stephen." } },
	{ "schluessel", "40t22b", { "Der Drache", "The dragon" },
		{ "Frau Gradiva möchte ihr Sparbuch haben. Es liegt im Kaminzimmer der Villa.",
		  "Mrs Gradiva would like to have her savings book. It is in the room with the fireplace in the villa." } },
	{ "geheimnis", "40t2kfd", { "Der Drache", "The dragon" },
		{ "Frau Gradiva sagt, der Drache schützt ihr Geheimnis.",
		  "Mrs Gradiva says that the dragon protects her secret." } },
	{ "klavierdrache", "40t2kse 81t2d", { "Der Drache", "The dragon" },
		{ "Gemeint ist der Drache auf dem Klavier.",
		  "She means the dragon on the piano." } },
	{ "spiegel", "81t2ktc", { "Der Drache", "The dragon" },
		{ "Das Tagebuch aus dem Geheimfach ist in Spiegelschrift geschrieben.",
		  "The diary from the secret compartment is in mirror writing." } },
	{ "wahrheit", "88t2t", { "Der Drache", "The dragon" },
		{ "Eric wurde nie entführt. Seine Stiefmutter hat ihn am 10. Juni 1961 im Waisenhaus in Neustadt ausgesetzt.",
		  "Eric was never kidnapped. His stepmother left him at the orphanage on 10 June 1961." } },
	{ "melodie", "70w22 70w23", { "Der Drache", "The dragon" },
		{ "In der leeren Villa spielt manchmal jemand Klavier, immer dieselbe Melodie.",
		  "Sometimes somebody plays the piano in the empty villa, always the same tune." } },
	{ "elise", "40w2x3e", { "Der Drache", "The dragon" },
		{ "Das Stück heißt \"Für Elise\" und ist von Beethoven.",
		  "The piece is called \"Für Elise\" and is by Beethoven." } },
	{ "klassentreffen", "35e2t1f", { "Axels Suche", "Axel's search" },
		{ "Axel telefoniert viel. Angeblich organisiert er ein Klassentreffen.",
		  "Axel is on the phone a lot. He says he is organising a class reunion." } },
	{ "keinmaedchen", "37t2n1", { "Axels Suche", "Axel's search" },
		{ "Auf seiner Liste sind alle Mädchen durchgestrichen.",
		  "All the girls on his list are crossed out." } },
	{ "seit1961", "35e2t4b 35e2t3b", { "Axels Suche", "Axel's search" },
		{ "Am Telefon fragt Axel nach jemandem, der 1961 gekommen ist.",
		  "On the phone, Axel asks about somebody who came in 1961." } },
	{ "klein", "35e2t7c", { "Axels Suche", "Axel's search" },
		{ "Axel hat einen Kinderarzt gefunden, der Dr. Klein heißt.",
		  "Axel has found a children's doctor called Dr Small." } },
	{ "liste", "50w2x5a 50w2x5b", { "Axels Suche", "Axel's search" },
		{ "Herr Quest hat die Liste der Waisenkinder von 1963 besorgt. Stefan müsste darauf stehen.",
		  "Mr Quest got the list of the orphans from 1963. Stephen should be on it." } },
	{ "verschwunden", "37w2t8a", { "Axels Suche", "Axel's search" },
		{ "Dr. Stefan Klein ist verschwunden. Man rief ihn zu einem kranken Kind unten am See.",
		  "Dr Stephen Small has disappeared. He was called to a sick child down by the lake." } },
	{ "noten", "80a31", { "In der Villa", "In the villa" },
		{ "Wer die Melodie auf dem Klavier spielen will, braucht die Noten.",
		  "To play the tune on the piano you need the sheet music." } }
};

const NoteTable kNotes4 = { kNotes, ARRAYSIZE(kNotes) };

}

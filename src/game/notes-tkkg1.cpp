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

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

// What the answers reveal, in the order of the notebook. The texts are our own
// short summaries, not the words of the game.
static const Note kNotes[] = {
	{ "weglaufen", "03g1ra 10t1rd", { "Katja", "Jennifer" },
		{ "Einfach wegzulaufen passt gar nicht zu Katja.",
		  "Simply running away is not like Jennifer at all." } },
	{ "sandra", "03t1ra 05k1rd", { "Katja", "Jennifer" },
		{ "Ihre beste Freundin ist Sandra.",
		  "Her best friend is Sandra." } },
	{ "zeichnen", "03k1rd", { "Katja", "Jennifer" },
		{ "Sie zeichnet sehr gut und will Kunst studieren.",
		  "She draws very well and wants to study art." } },
	{ "rucksack", "03w1rb", { "Katja", "Jennifer" },
		{ "In ihrem Zimmer fehlt nur der Rucksack mit den Schulsachen.",
		  "Only the backpack with her school things is missing from her room." } },
	{ "schulschluss", "10t1rb", { "Der Montag", "That Monday" },
		{ "Gegen 13.28 Uhr ging Katja von der Schule zu Fuß nach Hause. Da hat Sandra sie zuletzt gesehen.",
		  "At about 1:28 pm Jennifer walked home from school. That was the last time Sandra saw her." } },
	{ "mittag", "03k1ra", { "Der Montag", "That Monday" },
		{ "Nach dem Essen zu Hause war Katja gegen 15 Uhr mit am Kiosk.",
		  "After lunch at home Jennifer came along to the kiosk at about 3 pm." } },
	{ "ueberfall", "03g1rd", { "Der Montag", "That Monday" },
		{ "Drei maskierte Gangster haben die Bank überfallen, einer hatte eine Pistole. Sie flohen in einem schwarzen Auto.",
		  "Three masked gangsters robbed the bank, one had a pistol. They escaped in a black car." } },
	{ "flucht", "03t1rd", { "Der Montag", "That Monday" },
		{ "Auf der Flucht hat einer der Gangster den Zeitungsständer am Kiosk umgerissen.",
		  "While escaping, one of the gangsters knocked over the newspaper stand at the kiosk." } },
	{ "durcheinander", "03t1rc 03w1ra", { "Der Montag", "That Monday" },
		{ "Im Durcheinander nach dem Überfall hat am Kiosk niemand auf Katja geachtet.",
		  "In the confusion after the robbery nobody at the kiosk paid attention to Jennifer." } },
	{ "nachhilfezeit", "05g1ra", { "Nachhilfe bei Peter", "Tutoring with Peter" },
		{ "Katja kommt jeden Montag von 15.30 bis 16.30 Uhr zu Peter.",
		  "Jennifer comes to Peter every Monday from 3:30 to 4:30 pm." } },
	{ "viertelstunde", "05w1rb", { "Nachhilfe bei Peter", "Tutoring with Peter" },
		{ "Am letzten Montag ist Katja schon nach einer Viertelstunde wieder gegangen.",
		  "Last Monday Jennifer left again after only a quarter of an hour." } },
	{ "aufgeregt", "05g1rb 05k1rb", { "Nachhilfe bei Peter", "Tutoring with Peter" },
		{ "Am letzten Montag war Katja aufgeregt und unkonzentriert.",
		  "Last Monday Jennifer was nervous and could not concentrate." } },
	{ "geld", "05k1rc", { "Nachhilfe bei Peter", "Tutoring with Peter" },
		{ "Katja hat Peter diesmal nicht bezahlt. Sie sagte, sie hätte das Geld vergessen.",
		  "This time Jennifer did not pay Peter. She said she had forgotten the money." } },
	{ "bart", "05g1rc 05w1rc", { "Nachhilfe bei Peter", "Tutoring with Peter" },
		{ "Statt zu rechnen hat Katja am Montag Männer mit Bart gezeichnet.",
		  "Instead of doing maths Jennifer drew men with beards on Monday." } },
	{ "anruf", "10g1rc", { "Anruf und Bootshaus", "Phone call and boathouse" },
		{ "Geheim: Katja hat Sandra aus einer Telefonzelle angerufen, alles sei okay. Im Hintergrund tutete ein Schiff.",
		  "Secret: Jennifer called Sandra from a phone box and said all was well. A ship's horn sounded in the background." } },
	{ "traum", "08w1rb", { "Anruf und Bootshaus", "Phone call and boathouse" },
		{ "Katjas Oma hat vom Bootshaus geträumt. Dort waren sie früher oft zusammen.",
		  "Jennifer's grandma dreamt of the boathouse. They often used to be there together." } },
	{ "gespielt", "10t2rb", { "Anruf und Bootshaus", "Phone call and boathouse" },
		{ "Sandra und Katja haben früher oft im Bootshaus gespielt.",
		  "Sandra and Jennifer often used to play in the boathouse." } },
	{ "absuchen", "10g2rb 10k2rb 10t2ra", { "Anruf und Bootshaus", "Phone call and boathouse" },
		{ "Sandras Tipp: das Bootshaus noch einmal genau absuchen.",
		  "Sandra's tip: search the boathouse again very carefully." } },
	{ "nur-hier", "17k2rd 21k2ra", { "Die gestreifte Jacke", "The striped jacket" },
		{ "Solche Jacken gibt es bei Sports & More.",
		  "Jackets like that are sold at Sports and More." } },
	{ "ole", "17t2rc", { "Die gestreifte Jacke", "The striped jacket" },
		{ "Von der rot-weißen gab es nur zwei. Eine hat die Verkäuferin Barbara für ihren Freund Ole gekauft.",
		  "There were only two in red and white. Barbara, the shop assistant, bought one for her boyfriend Joe." } },
	{ "kuendigung", "17g2rd", { "Die gestreifte Jacke", "The striped jacket" },
		{ "Die Verkäuferin will nicht mehr lange bei Sports & More arbeiten.",
		  "The shop assistant does not want to work at Sports and More much longer." } },
	{ "royal", "20w2rd", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Das ist feinste englische Ware.",
		  "They are the finest English confectionery." } },
	{ "stammkunden", "20w2rc", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Wer so etwas mag, kauft immer im selben Spezialgeschäft. Herrn Sauerlichs Tipp: Sweet Dream.",
		  "People who like them always buy at the same special shop. Mr Sowerby's tip: Sweet Dreams." } },
	{ "fuehrt", "21t2rb 21w2ra", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Sweet Dream verkauft diese Marke.",
		  "Sweet Dreams sells this brand." } },
	{ "computer", "21t2rd 21w2rd 21g2rc", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Die Kunden und Bestellungen von Sweet Dream stehen im Computer.",
		  "Sweet Dreams keeps its customers and orders in the computer." } },
	{ "passwort", "21t2rd", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Der Computer ist mit einem Passwort geschützt.",
		  "The computer is protected by a password." } },
	{ "chefin", "21g2rb 21k2rc", { "Royal Chocolate Drops", "Royal Chocolate Drops" },
		{ "Die Chefin, Frau Johnson, ist auf der Messe in Köln.",
		  "The owner, Mrs Johnson, is at a confectionery fair." } },
	{ "einzige-frau", "23w1rb", { "Hotel Splendid", "Hotel Splendid" },
		{ "Es gibt nur einen weiblichen Gast, angeblich mit einem anderen Namen als Katja.",
		  "There is only one female guest, supposedly with a name other than Jennifer." } },
	{ "schneider", "23k2rd", { "Hotel Splendid", "Hotel Splendid" },
		{ "Dort wohnt ein junges Mädchen, ein Fräulein Schneider. Sie sei sehr krank und liege im Bett.",
		  "A young girl is staying there, a Miss Taylor. She is said to be very ill and in bed." } },
	{ "nachtportier", "23k2rc", { "Hotel Splendid", "Hotel Splendid" },
		{ "Früher gab es dort einen rothaarigen Nachtportier mit Bart.",
		  "There used to be a red-haired night porter with a beard." } }
};

const NoteTable kNotes1 = { kNotes, ARRAYSIZE(kNotes) };

}

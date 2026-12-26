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

// Notes for TKKG 9, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "regatta", "0002", { "Das Boot", "The boat" },
		{ "Internat und städtisches Gymnasium treten mit selbstgebauten Booten an. Der Preis ist eine Reise nach Bahiti.",
		  "The boarding school and the high school are racing home-made boats. The prize is a trip to Bahiti." } },
	{ "kaputt", "0020", { "Das Boot", "The boat" },
		{ "Am Nachmittag war das Boot noch heil. In der Nacht hat es jemand zerstört.",
		  "The boat was still fine in the afternoon. Somebody destroyed it that night." } },
	{ "krach", "0216", { "Das Boot", "The boat" },
		{ "Herr Wuchtig hat am Abend Krach gehört. Beim Gymnasium brannte kein Licht.",
		  "Mr Block heard a noise in the evening. There was no light on in the high school's boathouse." } },
	{ "abdruck", "0268", { "Das Boot", "The boat" },
		{ "Vor dem Fenster sind Fußabdrücke, mindestens Größe 48.",
		  "There are footprints below the window, at least size fourteen." } },
	{ "foto", "0275", { "Das Boot", "The boat" },
		{ "Karl hat die Fußabdrücke mit dem Notebook fotografiert.",
		  "Kevin has taken a photo of the footprints with the notebook." } },
	{ "fenster", "0241", { "Das Boot", "The boat" },
		{ "Jemand hat ins Bootshaus geguckt, ist aber nicht durchs Fenster eingestiegen.",
		  "Somebody looked into the boathouse, but did not climb in through the window." } },
	{ "prinz", "0008 0008a", { "Tebororo", "Tebororo" },
		{ "Tebororo ist der Thronfolger von Bahiti. Die Regatta war seine Idee.",
		  "Tebororo is the heir to the throne of Bahiti. The regatta was his idea." } },
	{ "tatort", "0232", { "Tebororo", "Tebororo" },
		{ "Herr Wuchtig hat ihn nach dem Krach am Bootshaus gesehen.",
		  "Mr Block saw him at the boathouse after the noise." } },
	{ "leugnet", "0527a", { "Tebororo", "Tebororo" },
		{ "Tebororo kann sich nicht erinnern, dass er am Bootshaus war.",
		  "Tebororo cannot remember being at the boathouse." } },
	{ "fuesse", "0240", { "Tebororo", "Tebororo" },
		{ "Die Fußspuren sind nicht von ihm. Seine Füße sind viel kleiner.",
		  "The footprints are not his. His feet are much smaller." } },
	{ "abschied", "0566a", { "Tebororo", "Tebororo" },
		{ "Er fürchtet, dass er für immer nach Hause muss.",
		  "He is afraid that he will have to go home for good." } },
	{ "bleiben", "0570a", { "Tebororo", "Tebororo" },
		{ "Er möchte viel lieber weiter aufs Internat gehen.",
		  "He would much rather stay at the boarding school." } },
	{ "video", "0154", { "Tebororo", "Tebororo" },
		{ "Das Video zeigt: Tebororo selbst hat Erkans Boot zerschlagen.",
		  "The video shows that Tebororo himself smashed Erkan's boat." } },
	{ "fund", "0271 0271a", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Am Bootshaus lag eine Puppe, die Tebororo ähnlich sieht.",
		  "There was a doll by the boathouse that looks like Tebororo." } },
	{ "angst", "0557", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Tebororo kann den Anblick der Puppe nicht ertragen.",
		  "Tebororo cannot bear the sight of the doll." } },
	{ "fischer", "0551a 0551b", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Als er klein war, starb ein Fischer. Danach fand man eine Puppe mit einer Nadel im Herzen.",
		  "When he was little, a fisherman died. Afterwards they found a doll with a needle in its heart." } },
	{ "erkan", "0392", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Erkan hat auch so eine Puppe gebastelt, für den Unterricht bei Frau Schmeichel.",
		  "Erkan has made a doll like that too, for Mrs Flatter's class." } },
	{ "haar", "0913", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Die Puppe vom Bootshaus ist neu und mit Menschenhaar gefüllt.",
		  "The doll from the boathouse is new and stuffed with human hair." } },
	{ "vertauscht", "0919a", { "Die Voodoo-Puppe", "The voodoo doll" },
		{ "Tebotito war im Museum und hat dort wohl die Puppen vertauscht.",
		  "Tebotito was at the museum and probably swapped the dolls there." } },
	{ "fair", "0317", { "Erkan", "Erkan" },
		{ "Erkan will gewinnen, aber es soll fair zugehen.",
		  "Erkan wants to win, but he wants it to be fair." } },
	{ "kamera", "0398 0399", { "Erkan", "Erkan" },
		{ "In seiner Eule steckt eine Kamera, falls jemand auch sein Boot zerstört.",
		  "There is a camera in his owl, in case somebody destroys his boat too." } },
	{ "zerstoert", "0333", { "Erkan", "Erkan" },
		{ "Jetzt ist auch sein Boot kaputt, und er hat keinen Plan davon.",
		  "Now his boat is broken too, and he has no plan of it." } },
	{ "handel", "0350 0351", { "Erkan", "Erkan" },
		{ "Karl gibt ihm ein Foto seines Bootes und bekommt dafür das Video.",
		  "Kevin gives him a photo of his boat and gets the video in return." } },
	{ "paar", "0729 0732", { "Albertson und Schmeichel", "Albertson and Flatter" },
		{ "Herr Albertson und Frau Schmeichel treffen sich heimlich im Park.",
		  "Mr Albertson and Mrs Flatter meet in secret in the park." } },
	{ "geheim", "0747", { "Albertson und Schmeichel", "Albertson and Flatter" },
		{ "Der Direktor des Gymnasiums darf nichts davon wissen.",
		  "The head of the high school must not know about it." } },
	{ "puppen", "0705", { "Albertson und Schmeichel", "Albertson and Flatter" },
		{ "Tebotito hat bei Frau Schmeichel die vier Puppen mitgenommen, die euch ähnlich sehen.",
		  "Tebotito took the four dolls that look like you from Mrs Flatter's classroom." } },
	{ "reisefuehrer", "0698", { "Albertson und Schmeichel", "Albertson and Flatter" },
		{ "Frau Schmeichel hat Herrn Albertson einen Reiseführer über die Karibik gegeben.",
		  "Mrs Flatter gave Mr Albertson a travel guide to the Caribbean." } },
	{ "thronfolge", "0858", { "Bahiti", "Bahiti" },
		{ "Der älteste Sohn folgt auf den Thron. Ist er noch zu jung, regiert ein älterer Verwandter, etwa der Bruder des Königs.",
		  "The eldest son succeeds to the throne. If he is too young, an older relative rules, such as the king's brother." } },
	{ "krank", "0784", { "Bahiti", "Bahiti" },
		{ "Tebotito behauptet, der König sei sehr krank.",
		  "Tebotito says that the king is very ill." } },
	{ "smaragde", "0953", { "Bahiti", "Bahiti" },
		{ "Auf der Insel werden Smaragde vermutet. Der König setzt aber auf Touristen.",
		  "There may be emeralds on the island. But the king is counting on tourists." } },
	{ "kalender", "1048", { "Bahiti", "Bahiti" },
		{ "Das Zahlenschloss der Vitrine ist der Tag, an dem Tebotito Priester wurde, nach dem Kalender von Bahiti.",
		  "The number for the glass case is the day Tebotito became a priest, by the Bahitian calendar." } },
	{ "hotel", "0570b", { "Tebotito", "Tebotito" },
		{ "Tebororos Onkel Tebotito wohnt im Hotel Royal, Zimmer 107.",
		  "Tebororo's uncle Tebotito is staying at the Hotel Royal, room 107." } },
	{ "grosse", "0984", { "Tebotito", "Tebotito" },
		{ "Tebotito hat riesige Füße. Die Abdrücke am Bootshaus sind von ihm.",
		  "Tebotito has huge feet. The footprints by the boathouse are his." } },
	{ "absage", "0996", { "Tebotito", "Tebotito" },
		{ "Er will von der Regatta nichts mehr wissen.",
		  "He does not want to hear any more about the regatta." } },
	{ "priester", "0819", { "Tebotito", "Tebotito" },
		{ "Das Foto im Reiseführer zeigt ihn als Voodoo-Priester.",
		  "The photo in the travel guide shows him as a voodoo priest." } },
	{ "hypnose", "0194", { "Tebotito", "Tebotito" },
		{ "Beim zweiten Boot war er dabei. Tebororo macht nach, was er mit der Puppe vormacht.",
		  "He was there when the second boat was smashed. Tebororo copies what he does with the doll." } },
	{ "plan", "0622a", { "Tebotito", "Tebotito" },
		{ "Tebororo soll schweigen und Tebotito für ihn regieren. Das Volk soll nach Smaragden graben.",
		  "Tebororo is to be silent while Tebotito rules for him. The people are to dig for emeralds." } },
	{ "gefangen", "1110", { "Tebotito", "Tebotito" },
		{ "Tebotito hält seinen Bruder, den König, im Palast gefangen.",
		  "Tebotito is holding his brother, the king, prisoner in the palace." } }
};

const NoteTable kNotes9 = { kNotes, ARRAYSIZE(kNotes) };

}

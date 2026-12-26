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

// Notes for TKKG 5, own short summaries of what the player has heard.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/notes.h"

#include "common/util.h"

namespace Game {

static const Note kNotes[] = {
	{ "terry", "0003c 0003d", { "Der Fall Terry", "The Terry case" },
		{ "Frau Bleibtreus Foxterrier Terry ist vor der Zoohandlung verschwunden. Er war dort angebunden.",
		  "Mrs Faithfull's fox terrier Terry disappeared outside the pet shop. He had been tied up there." } },
	{ "chef", "0007a 0107b", { "Der Fall Terry", "The Terry case" },
		{ "An dem Tag war nur der Inhaber im Laden, Herr Boldewin. Ihm ist nichts aufgefallen.",
		  "Only the owner, Mr Baldwin, was in the shop that day. He did not notice anything." } },
	{ "pfiff", "0349b", { "Der Fall Terry", "The Terry case" },
		{ "Terry antwortet auf die Hundepfeife mit dreimaligem Bellen.",
		  "Terry answers the dog whistle by barking three times." } },
	{ "fremde", "0355c 0355e", { "Der Fall Terry", "The Terry case" },
		{ "Fremde führten in Frau Bleibtreus Straße Hunde aus. Auf dem Rückweg wurden die Tiere getragen, als wären sie verletzt.",
		  "Strangers were walking dogs in Mrs Faithfull's street. On the way back they carried the animals as if they were injured." } },
	{ "verdacht", "0355f 0512b", { "Der Fall Terry", "The Terry case" },
		{ "Vielleicht fängt jemand Hunde für geheime Hundekämpfe.",
		  "Maybe somebody is catching dogs for secret dog fights." } },
	{ "gaby", "0145a 0018", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Gaby soll in der Zoohandlung Fischfutter gestohlen haben. Es gibt ein Videoband davon.",
		  "Katie is said to have stolen fish food from the pet shop. There is a video tape of it." } },
	{ "aehnlich", "0022", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Cora sagt, drei Frauen sehen Gaby ähnlich: Lottie aus dem Sonnenstudio, die Optikerin und Coras eigene Mutter.",
		  "Cora says three women look like Katie: Lottie from the solarium, the optician and Cora's own mother." } },
	{ "hinterhof", "0782", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Auf dem Video kommt die Diebin vom Hinterhof.",
		  "On the video the thief comes from the back yard." } },
	{ "haare", "0784", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Die Haare der Diebin bewegen sich nicht. Sie trägt eine Perücke.",
		  "The thief's hair does not move. She is wearing a wig." } },
	{ "absicht", "0786 0788", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Die Diebin wollte gefilmt werden und trug die gleichen Sachen wie Gaby. Der Verdacht sollte auf Gaby fallen.",
		  "The thief wanted to be filmed and wore the same clothes as Katie. Katie was meant to be suspected." } },
	{ "verbot", "0151b", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Herr Boldewin hat Gabys Ladenverbot aufgehoben.",
		  "Mr Baldwin has lifted Katie's ban from the shop." } },
	{ "hinweis", "0220", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Cora hat Herrn Boldewin gerufen, als Gaby im Schuppen war.",
		  "Cora called Mr Baldwin when Katie was in the shed." } },
	{ "mantel", "0599 0567c", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Im Tierheim hing ein Mantel wie der von Gaby. Er gehört Cora.",
		  "There was a coat like Katie's at the animal shelter. It belongs to Cora." } },
	{ "peruecke", "0662", { "Der Ladendiebstahl", "The shoplifting" },
		{ "In einem Schließfach im Sonnenstudio lag eine blonde Perücke.",
		  "There was a blond wig in a locker at the solarium." } },
	{ "stiefel", "0855 0856b", { "Der Ladendiebstahl", "The shoplifting" },
		{ "Die Punkerin an der Fabrik trägt Stiefel wie Gaby. Sie lagen plötzlich dort.",
		  "The punk girl at the factory is wearing boots like Katie's. They were suddenly lying there." } },
	{ "quittung", "0326", { "Der Ladendiebstahl", "The shoplifting" },
		{ "In der Manteltasche steckte die Quittung für Perücke, Mantel, Stiefel und Sonnenbrille.",
		  "In the coat pocket was the receipt for the wig, the coat, the boots and the sunglasses." } },
	{ "job", "0129 0104", { "Cora", "Cora" },
		{ "Cora arbeitet in der Zoohandlung. Früher hat sie im Sonnenstudio ausgeholfen.",
		  "Cora works at the pet shop. She used to help out at the solarium." } },
	{ "tochter", "0533", { "Cora", "Cora" },
		{ "Cora ist die Tochter von Frau Klinke aus dem Tierheim.",
		  "Cora is the daughter of the woman who runs the dog project at the animal shelter." } },
	{ "commander", "0543b 0543d", { "Cora", "Cora" },
		{ "Als Cora im Tierheim war, verschwand der Kampfhund Commander. Sein Käfig stand plötzlich offen.",
		  "When Cora was at the animal shelter, the fighting dog Commander disappeared. His cage was suddenly open." } },
	{ "geld", "0567a 0270", { "Cora", "Cora" },
		{ "Cora kauft ständig teure Kleider. Niemand weiß, woher sie das Geld hat.",
		  "Cora keeps buying expensive clothes. Nobody knows where she gets the money." } },
	{ "sonnenbank", "0818 0637b", { "Cora", "Cora" },
		{ "Tim hat einen Sonnenbrand, weil jemand Geld in die Sonnenbank nachgeworfen hat. Cora hatte auf das Studio aufgepasst.",
		  "Tiger is sunburnt because somebody put more money into the sunbed. Cora had been looking after the solarium." } },
	{ "freund", "0790", { "Cora", "Cora" },
		{ "Auf einem Video ohne Etikett ist zu sehen, dass Cora und Domian Selch ein Paar sind.",
		  "A video without a label shows that Cora and Domion Silk are a couple." } },
	{ "spenden", "0547b", { "Der Weihnachtsmann", "Father Christmas" },
		{ "Das Tierheim weiß nichts von einem Weihnachtsmann, der für die Tiere sammelt.",
		  "The animal shelter knows nothing about a Father Christmas who collects for the animals." } },
	{ "job2", "0083a", { "Der Weihnachtsmann", "Father Christmas" },
		{ "Er sagt nicht gern, womit er sein Geld verdient. Mal dies, mal das.",
		  "He does not like to say how he earns his money. A bit of this and a bit of that." } },
	{ "fabrik", "0877", { "Der Weihnachtsmann", "Father Christmas" },
		{ "Karl glaubt, dass er den Weihnachtsmann vor der alten Fabrik wiedererkannt hat.",
		  "Kevin thinks he has recognised Father Christmas outside the old factory." } },
	{ "telefon", "0872", { "Der Weihnachtsmann", "Father Christmas" },
		{ "Er hat mit einem Domian telefoniert. Es ging um viel Geld und um eine Hundeleine.",
		  "He talked to someone called Domion on the phone. It was about a lot of money and a dog lead." } },
	{ "auto", "0477 0482", { "Der Anschlag", "The attack" },
		{ "Ein kleiner Lieferwagen fuhr auf Frau Bleibtreu zu. Sie stürzte und brach sich das Bein. Der Fahrer lachte.",
		  "A small van drove at Mrs Faithfull. She fell and broke her leg. The driver laughed." } },
	{ "dalmatiner", "0477 0379", { "Der Anschlag", "The attack" },
		{ "Auf dem Beifahrersitz saß ein Dalmatiner. Herr Bleibtreu ist blind, aber er hat sich das Bellen gemerkt.",
		  "There was a Dalmatian in the passenger seat. Mr Faithfull is blind, but he remembers the bark." } },
	{ "leine", "0394b 0394c", { "Der Anschlag", "The attack" },
		{ "Die Hundeleine war aus Leder und hatte eine Goldprägung. Sie stammt wohl von einer teuren Marke.",
		  "The dog lead was made of leather with gold lettering. It is probably from an expensive brand." } },
	{ "beweis", "0416", { "Der Anschlag", "The attack" },
		{ "Herr Bleibtreu hat den Unfallhund auf dem Band erkannt.",
		  "Mr Faithfull has recognised the dog from the accident on the tape." } },
	{ "gefunden", "0402 0403a", { "Der Anschlag", "The attack" },
		{ "Die Leine lag im Zimmer des Untermieters Domian Selch.",
		  "The lead was in the room of the lodger, Domion Silk." } },
	{ "zettel", "0492", { "Der Anschlag", "The attack" },
		{ "Auf seinem Zettel ist die 48 durchgestrichen. Daneben stehen die 49 und eine Warnung vor Tauwetter.",
		  "On his note, 48 is crossed out. Next to it are 49 and a warning about the thaw." } },
	{ "wachhund", "0177", { "Hof und Fabrik", "Yard and factory" },
		{ "Hinter der Zoohandlung liegt ein Hof. Der Wachhund heißt Pascha.",
		  "There is a yard behind the pet shop. The watchdog is called Pasha." } },
	{ "spuren", "0314 0315", { "Hof und Fabrik", "Yard and factory" },
		{ "Die Spuren führen vom Laden zum Schuppen. Auf dem Rückweg war etwas Schweres zu tragen. Im Schnee könnte Blut sein.",
		  "The tracks lead from the shop to the shed. Something heavy was carried on the way back. There may be blood in the snow." } },
	{ "fluchtweg", "0676c 0676d", { "Hof und Fabrik", "Yard and factory" },
		{ "Zwischen der alten Fabrik und dem Zooladen gibt es einen alten Fluchtweg.",
		  "There is an old escape route between the old factory and the pet shop." } },
	{ "gesehen", "0036a 0036b", { "Hof und Fabrik", "Yard and factory" },
		{ "Gaby hat Terry gesehen. Auch der Name Commander fiel.",
		  "Katie has seen Terry. She also heard the name Commander." } },
	{ "zugenagelt", "0323", { "Hof und Fabrik", "Yard and factory" },
		{ "Der Gang vom Schuppen zur Fabrik ist jetzt zugenagelt.",
		  "The passage from the shed to the factory is boarded up now." } },
	{ "hunde", "0871a", { "Hof und Fabrik", "Yard and factory" },
		{ "In der Fabrik bellen manchmal Hunde, obwohl sie leer sein soll.",
		  "Dogs sometimes bark in the factory although it is supposed to be empty." } },
	{ "schacht", "0816", { "Hof und Fabrik", "Yard and factory" },
		{ "Der Wagen der Bande steht über einem Kanalschacht. Dort geht es in die Fabrik.",
		  "The gang's van is parked over a manhole. That is the way into the factory." } }
};

const NoteTable kNotes5 = { kNotes, ARRAYSIZE(kNotes) };

}

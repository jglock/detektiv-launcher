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

// Hints for TKKG 1, and what the tables of the other games have in common. The
// conditions are those of the scripts of the game: the object gLevel keeps what
// has happened in three lists, one for each part.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "game/games.h"
#include "game/hints.h"

#include "common/util.h"
#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/movie.h"

namespace Game {

static const Hint kHints[] = {
	{ "anfang",
		{ "Der Fall beginnt, sobald du dich angemeldet hast. Was du verpasst, erzählt dir das Spiel am Anfang selbst.",
		  "The case begins as soon as you have signed in. The game itself tells you how it all started." },
		{ "Klick auf dem Ausweis auf \"Neues Mitglied\", tipp deinen Namen ein und klick auf OK. Wenn du schon gespielt hast, klick auf \"Mitglied\".",
		  "Click on \"New member\" on the pass, type your name and click OK. If you have played before, click on \"Member\"." } },

	// Part 1: Katja is missing. The four steps can be done in any order.
	{ "zeitung",
		{ "In der Stadt ist gerade noch mehr passiert als Katjas Verschwinden. Darüber wird bestimmt berichtet.",
		  "Jennifer's disappearance is not the only thing that has happened in town. Somebody must have written about it." },
		{ "Geh auf der Karte zum Kiosk und klick auf die Zeitung, die links neben dem Fenster hängt. Vorher triffst du an der Schule niemanden an.",
		  "Go to the kiosk on the map and click on the newspaper that hangs to the left of the window. Before that, nobody is at the school." } },
	{ "sandra",
		{ "Katjas beste Freundin Sandra weiß mehr, als sie allen erzählt. Mit einem Mädchen redet sie offener.",
		  "Jennifer's best friend Sandra knows more than she tells everybody. She is more open with a girl." },
		{ "Geh mit Gaby zur Schule, klick auf die Gruppe an der Haltestelle und stell eine Frage. Danach steht eine neue Frage zur Auswahl, meistens erst beim nächsten Besuch: Frag Sandra, ob sie in der Zwischenzeit etwas herausgefunden hat.",
		  "Go to the school with Gaby, click on the group at the bus stop and ask a question. After that there is a new question, usually on the next visit: ask Sandra if she has found out anything in the meantime." } },
	{ "mahnung",
		{ "Peter ist nicht immer da. Wenn er weg ist, kannst du dir in Ruhe ansehen, was bei ihm herumliegt.",
		  "Peter is not always there. When he is away you can have a good look at what he leaves lying around." },
		{ "Besuch Peter mehrmals, egal mit wem. Bei jedem vierten Besuch ist er nicht da. Klick dann auf das Papier rechts auf dem Tisch. Es ist eine Mahnung, und sie kommt in die TKKG-Kiste.",
		  "Visit Peter several times, no matter with whom. Every fourth time he is not there. Then click on the paper on the right of the table. It is a final demand, and it goes into the TKKG box." } },
	{ "oma",
		{ "Katjas Oma macht nicht jedem auf. Ihre Familie hat ein besonderes Klingelzeichen. Und Klößchen lässt sich keinen Kuchen entgehen.",
		  "Jennifer's grandma does not open the door to everybody. Her family has a special way of ringing the bell. And Willi never misses a chance to eat cake." },
		{ "Geh mit Klößchen zum Hochhaus und klingel viermal kurz hintereinander bei F. Peper. Klick in der Küche auf den Bilderrahmen an der Wand und dann auf das große Foto mit dem Segelboot oben in der Mitte.",
		  "Go to the block of flats with Willi and ring the bell of F. Peper four times in a row. In the kitchen, click on the picture frame on the wall and then on the large photo with the sailing boat at the top in the middle." } },
	{ "bootshaus",
		{ "Sandras Geheimnis, der Traum und das Foto von Oma Peper: Alles führt zu einem Ort am Wasser. Der Hund dort bewacht die Tür jetzt nicht mehr.",
		  "Sandra's secret, the dream and the photo of Grandma Peper: everything leads to a place by the water. The dog there no longer guards the door." },
		{ "Geh zum Bootshaus, egal mit wem, und klick auf die Tür des linken Hauses.",
		  "Go to the boathouse, no matter with whom, and click on the door of the house on the left." } },

	// Part 2: Jennifer has been kidnapped from the boathouse
	{ "papier",
		{ "Wer es eilig hat, verliert leicht etwas. Habt ihr den Tatort wirklich gründlich abgesucht?",
		  "People in a hurry easily lose something. Have you really searched the scene of the crime thoroughly?" },
		{ "Geh noch einmal ins Bootshaus und klick auf das kleine Papier auf dem Steg links, vor den gelben Gummistiefeln. Wenn der Hund vor der Tür sitzt, komm einfach noch einmal wieder.",
		  "Go into the boathouse again and click on the small piece of paper on the jetty on the left, in front of the yellow wellingtons. If the dog is at the door, simply come back once more." } },
	{ "vater",
		{ "Das Papier stammt von einer ganz besonderen Schokolade. In Klößchens Familie gibt es einen Fachmann dafür.",
		  "The paper comes from a very special chocolate. There is an expert on that in Willi's family." },
		{ "Geh mit Klößchen zur Villa Sauerlich, klick auf die Tür und frag Berta, ob sein Vater da ist. Frag dann den Vater, ob er jemanden kennt, der solche Schokotrops isst. Fehlt eine der Fragen noch, stell erst eine andere und komm wieder.",
		  "Go to the Sowerbys' villa with Willi, click on the door and ask Berta if his father is in. Then ask his father if he knows anybody who eats chocolate drops like these. If one of the questions is still missing, ask another one first and come back." } },
	{ "brief",
		{ "Eine gestreifte Jacke wie die der Gangster gibt es nur in einem Laden. Dort lohnt sich für Gaby mehr als ein Besuch.",
		  "Only one shop sells a striped jacket like that of the gangsters. It is worth more than one visit for Gaby." },
		{ "Geh mit Gaby zu Sports & More. Spätestens beim zweiten Besuch steckt in der roten Handtasche hinter der Theke, links neben der Verkäuferin, ein Brief. Klick darauf, dann kommt er in die TKKG-Kiste.",
		  "Go to Sports and More with Gaby. On the second visit at the latest there is a letter in the red handbag behind the counter, to the left of the shop assistant. Click on it to put it into the TKKG box." } },
	{ "sweetdream",
		{ "Wer Royal Chocolate Drops kauft, ist im Sweet Dream bekannt. Der Laden gehört Gabys Tante.",
		  "Whoever buys Royal Chocolate Drops is known at Sweet Dreams. The shop belongs to Gaby's aunt." },
		{ "Geh mit Gaby zu den Läden, klick auf die Tür vom Sweet Dream und frag die Verkäuferin nach den Royal Chocolate Drops. Fehlt die Frage noch, stell erst andere und komm wieder. Danach hast du am Computer eine Minute Zeit.",
		  "Go to the shops with Gaby, click on the door of Sweet Dreams and ask the shop assistant about Royal Chocolate Drops. If the question is still missing, ask others first and come back. After that you have one minute at the computer." } },
	{ "passwort",
		{ "Das Passwort ist ein Name mit neun Buchstaben. Im Laden sitzt jemand mit Federn, der genau so heißt.",
		  "The password is a name with nine letters. Somebody with feathers in the shop has exactly that name." },
		{ "Das Passwort ist PAVAROTTI. Klick jedes Feld einzeln an, tipp den Buchstaben und klick am Ende auf OK. Klick dann auf \"Kunden\", halte den roten Pfeil nach unten gedrückt und klick auf Schneider, Karl.",
		  "The password is PAVAROTTI. Click on every single field, type the letter and click OK in the end. Then click on \"Customers\", hold down the red arrow that points down and click on Taylor, Tim." } },

	// Part 3: Hotel Splendid and the station
	{ "ohne-brief",
		{ "Euch fehlt ein Beweisstück aus Teil 2: die geheime Botschaft aus der Handtasche der Verkäuferin. Ohne sie ist der Fall nicht zu lösen.",
		  "You are missing something from part 2: the secret message from the handbag of the shop assistant. Without it the case cannot be solved." },
		{ "Geh zum Hotel Splendid, nimm den Schlüssel 175 aus dem Regal hinter der Theke, klick damit auf die Tür 175 oben rechts und im Zimmer auf das Wasserglas. Geh dann zum Bahnhof, lass die Zeit ablaufen und wähl \"Ja\". Teil 2 beginnt von vorn. Geh diesmal mit Gaby zweimal zu Sports & More und klick auf den Brief in der roten Handtasche.",
		  "Go to the Hotel Splendid, take the key 175 from the shelf behind the counter, click with it on door 175 at the top right and then on the glass of water in the room. Go to the station, let the time run out and choose \"Yes\". Part 2 starts again. This time go to Sports and More twice with Gaby and click on the letter in the red handbag." } },
	{ "zimmer",
		{ "Im Computer stand, wo Schneider wohnt. Im Hotel Splendid ist gerade niemand am Empfang, und die Schlüssel hängen gleich dahinter.",
		  "The computer said where Taylor lives. Nobody is at the reception of the Hotel Splendid right now, and the keys hang right behind it." },
		{ "Geh zum Hotel Splendid und klick auf das Regal hinter der Theke. Nimm den Schlüssel 175 und klick damit auf die Tür 175 ganz rechts oben an der Treppe.",
		  "Go to the Hotel Splendid and click on the shelf behind the counter. Take the key 175 and click with it on door 175 at the far right at the top of the stairs." } },
	{ "zimmer-offen",
		{ "Im Zimmer 175 gibt es noch etwas zu entdecken. Der Portier hat jetzt nichts mehr dagegen.",
		  "There is still something to discover in room 175. The porter no longer minds." },
		{ "Geh zum Hotel Splendid und klick auf die Tür 175 ganz rechts oben an der Treppe.",
		  "Go to the Hotel Splendid and click on door 175 at the far right at the top of the stairs." } },
	{ "wasser",
		{ "Katja ist betäubt. Neben dem Bett steht etwas, das sie wach machen könnte.",
		  "Jennifer has been drugged. There is something beside the bed that could wake her up." },
		{ "Klick auf das volle Wasserglas auf dem Tisch.",
		  "Click on the full glass of water on the table." } },
	{ "ohrring",
		{ "Seht euch den Tisch im Zimmer aus der Nähe an. Ein Beweisstück gehört in die TKKG-Kiste.",
		  "Have a closer look at the table in the room. A piece of evidence belongs into the TKKG box." },
		{ "Klick auf den Tisch und dann auf den Ohrring in der kleinen Schachtel. Ohne ihn erwischt ihr die Gangster am Ende nicht.",
		  "Click on the table and then on the earring in the small box. Without it you will not catch the gangsters in the end." } },
	{ "scheibe",
		{ "Auf dem Tisch liegt etwas mit zwei Alphabeten. Erinnert ihr euch an den unlesbaren Brief von Sports & More?",
		  "On the table there is something with two alphabets. Do you remember the unreadable letter from Sports and More?" },
		{ "Klick auf den Tisch und dann auf die runde Scheibe mit den Buchstaben. Dort liegt auch der Brief.",
		  "Click on the table and then on the round disc with the letters. The letter is there, too." } },
	{ "geheimtext",
		{ "Die ersten beiden Buchstaben des Briefs, H und W, sagen, wie die Scheibe stehen muss. Darum haben sie auch keine Felder.",
		  "The first two letters of the letter, H and W, say how the disc has to be set. That is why they have no fields." },
		{ "Dreh mit den äußeren Pfeilen, bis im roten Rahmen außen H steht, dann mit den inneren, bis innen W steht. Ab jetzt nur noch mit den äußeren: Steht innen ein Buchstabe des Briefs, klick auf die Felder darunter. Heraus kommt: SCHLUESSEL FUER BEUTE IM HOTEL, OLE.",
		  "Turn with the outer arrows until the outer letter in the red frame is H, then with the inner ones until the inner letter is W. From now on use only the outer arrows: when a letter of the message is inside, click on the fields below it. The result is: KEY FOR LOOT IN HOTEL, JOE." } },
	{ "telefon",
		{ "Mit bewaffneten Bankräubern solltet ihr nicht allein fertig werden müssen. Gabys Vater ist Kommissar.",
		  "You should not have to deal with armed bank robbers on your own. Gaby's father is a police inspector." },
		{ "Klick im Hotelzimmer 175 auf den Tisch und dann auf das grüne Telefon. Fahrt erst danach zum Bahnhof.",
		  "Click on the table in hotel room 175 and then on the green telephone. Do not go to the station before that." } },
	{ "portier",
		{ "Der Geheimtext verrät, wo der Schlüssel für die Beute ist. Der Portier ist inzwischen wieder da.",
		  "The secret message says where the key for the loot is. The porter is back by now." },
		{ "Geh zum Hotel Splendid und klick auf den Portier. Er gibt euch einen Brief, in dem der Schlüssel eines Schließfachs steckt.",
		  "Go to the Hotel Splendid and click on the porter. He gives you a letter with the key of a locker in it." } },
	{ "schliessfach",
		{ "Der Schlüssel aus dem Brief passt zu einem Schließfach. Davon gibt es in der Stadt nur an einem Ort welche.",
		  "The key from the letter belongs to a locker. There is only one place in town that has some." },
		{ "Geh zum Bahnhof und klick links zwischen Gleis 4 und Gleis 3 auf das Schild mit dem Koffer. Klick dann mit dem Schlüssel auf das Fach 123.",
		  "Go to the station and click on the sign with the suitcase on the left, between platforms 4 and 3. Then click with the key on locker 123." } },
	{ "gleis4",
		{ "Katja hat gesagt, wohin die Gangster wollen: zum Flughafen. Auf den Fahrplan ist heute kein Verlass. Frag lieber jemanden in Uniform.",
		  "Jennifer said where the gangsters want to go: to the airport. The timetable is not reliable today. Better ask somebody in uniform." },
		{ "Der Flughafen-Express fährt heute von Gleis 4. Klick in der Halle auf die 4 und dann auf die zwei Männer, die ganz oben links auf der Treppe stehen.",
		  "Today the airport express leaves from platform 4. Click on the 4 in the hall and then on the two men at the very top of the stairs on the left." } },
	{ "gleis3",
		{ "Die Gangster wollen zum Flughafen. Vielleicht ist es diesmal ein anderes Gleis als beim letzten Mal. Der Fahrplan und die Frau in Uniform helfen.",
		  "The gangsters want to go to the airport. Maybe it is another platform than last time. The timetable and the woman in uniform can help." },
		{ "Der Flughafen-Express fährt diesmal von Gleis 3. Klick in der Halle auf die 3 und dann auf die Männer, die rechts oben an der Treppe direkt vor dem Zug stehen.",
		  "This time the airport express leaves from platform 3. Click on the 3 in the hall and then on the men at the top of the stairs on the right, directly in front of the train." } },
	{ "zu-frueh",
		{ "Diesmal entkommen die Gangster leider, denn im Hotel habt ihr noch etwas übersehen. Ihr bekommt aber gleich eine neue Chance.",
		  "This time the gangsters get away, because you have missed something at the hotel. But you will soon get another chance." },
		{ "Lass die Zeit ablaufen und wähl \"Ja\", um den Teil noch einmal zu spielen. Nimm diesmal im Hotelzimmer 175 den Ohrring mit, lös den Geheimtext und ruf Kommissar Glockner an, bevor du zum Bahnhof gehst.",
		  "Let the time run out and choose \"Yes\" to play the part again. This time take the earring from hotel room 175, solve the secret message and phone Inspector Glockner before you go to the station." } },
	{ "abfahrt",
		{ "Der Zug ist weg, aber das war nicht die letzte Chance.",
		  "The train has gone, but that was not the last chance." },
		{ "Wähl \"Ja\", dann spielst du den Teil noch einmal. Geh wieder ins Hotelzimmer 175, zum Portier und zum Bahnhof. Achte darauf: Der Flughafen-Express fährt beim nächsten Mal von einem anderen Gleis.",
		  "Choose \"Yes\" to play the part again. Go to hotel room 175, to the porter and to the station again. Mind that the airport express leaves from another platform next time." } },
	{ "ende",
		{ "Der Fall ist gelöst. Jetzt darfst du dich zurücklehnen.",
		  "The case is solved. Now you can lean back." },
		{ "Es gibt nichts mehr zu tun. Schau dir das Ende an.",
		  "There is nothing left to do. Enjoy the ending." } }
};

static const Hint &hint(const char *id) {
	for (const Hint &h : kHints) {
		if (!strcmp(h.id, id))
			return h;
	}
	error("Unknown hint %s", id);
}

static Director::Datum global(const char *name) {
	return Director::g_lingo && Director::g_lingo->_globalvars.contains(name) ? Director::g_lingo->_globalvars.getVal(name) : Director::Datum();
}

static Director::Datum property(const char *object, const char *name) {
	Director::Datum value = global(object);
	if (value.type != Director::OBJECT || !value.u.obj->hasProp(name))
		return Director::Datum();
	return value.u.obj->getProp(name);
}

/** Whether something has happened that the game keeps in one of its lists. */
static bool done(const char *list, const char *event) {
	const Director::Datum events = property("gLevel", list);
	if (events.type != Director::ARRAY)
		return false;
	for (const Director::Datum &item : events.u.farr->arr) {
		if (item.asString().equalsIgnoreCase(event))
			return true;
	}
	return false;
}

static const char *currentId() {
	Director::Movie *movie = Director::g_director ? Director::g_director->getCurrentMovie() : nullptr;
	Common::String name = movie ? movie->getMacName() : Common::String();
	name.toLowercase();
	if (name.hasPrefix("intro") || name.hasPrefix("ausweis") || global("gLevel").type != Director::OBJECT)
		return "anfang";
	if (name.hasPrefix("sz29") || name.hasPrefix("sz32") || name.hasPrefix("sz33") || name.hasPrefix("outro"))
		return "ende";

	const int phase = global("gPhase").asInt();
	if (name.hasPrefix("score")) // the way from the start to the pass, and from the credits to the end
		return phase == 1 ? "anfang" : "ende";
	if (phase == 1) {
		if (!done("mLevel1", "Zeitung"))
			return "zeitung";
		if (!done("mLevel1", "GQC10"))
			return "sandra";
		if (!done("mLevel1", "WBootshaus"))
			return "oma";
		return done("mLevel1", "Mahnung") ? "bootshaus" : "mahnung";
	}
	if (phase == 2 && !done("mLevel3", "Schneider")) {
		if (name.hasPrefix("sz22"))
			return "passwort";
		if (!done("mLevel2", "schokopapier"))
			return "papier";
		if (!done("mLevel2", "WC20"))
			return "vater";
		// The game lets the player go on without the letter, but then the last part cannot be solved
		return done("mLevel2", "Botschaft") ? "sweetdream" : "brief";
	}

	const bool water = done("mLevel3", "Wasser"), earring = done("mLevel3", "Ohrring"), solved = done("mLevel3", "Dechiffriert");
	const bool phoned = done("mLevel3", "Glockner"), key = done("mLevel3", "Schluessel"), loot = done("mLevel3", "Beute");
	if (!done("mLevel2", "Botschaft"))
		return "ohne-brief";
	const bool countdown = global("gPlace").asString() == "40C";
	if (loot || (countdown && (water || key))) { // afterwards the lists are empty again
		// The train leaves in two minutes. The gangsters come only if nothing is missing.
		if (!earring || !phoned || !loot)
			return "zu-frueh";
		if (countdown && global("gClock").type != Director::OBJECT)
			return "abfahrt";
		// The platform changes with every try. The scene chooses it when the clock starts, right after the letter.
		const Director::Datum platform = property("GAktSzObj", "mFall");
		if (platform.type == Director::INT)
			return platform.asInt() == 3 ? "gleis3" : "gleis4";
		return done("mLevel3", "FinaleA") ? "gleis3" : "gleis4";
	}
	if (name.hasPrefix("sz28") && !solved)
		return "geheimtext";
	const bool inRoom = name.hasPrefix("sz25") || name.hasPrefix("sz28");
	const bool roomDone = earring && solved && phoned;
	if (!roomDone && !inRoom)
		return phoned ? "zimmer-offen" : "zimmer";
	if (!water && !phoned)
		return "wasser";
	if (!earring)
		return "ohrring";
	if (!solved)
		return "scheibe";
	if (!phoned)
		return "telefon";
	return key ? "schliessfach" : "portier";
}

// --- TKKG 2 to 9 -----------------------------------------------------------

static bool contains(const Director::Datum &list, const Common::String &item) {
	if (list.type != Director::ARRAY)
		return false;
	for (const Director::Datum &entry : list.u.farr->arr) {
		if (entry.asString().equalsIgnoreCase(item))
			return true;
	}
	return false;
}

bool inMovie(const char *name) {
	Director::Movie *movie = Director::g_director ? Director::g_director->getCurrentMovie() : nullptr;
	return movie && movie->getMacName().hasPrefixIgnoreCase(name);
}

int phase() {
	return g_running >= 5 ? atoi(property("gLevelObj", "mLevel").asString().c_str()) : global("gPhase").asInt();
}

bool isLevel(const char *level) {
	return property("gLevelObj", "mLevel").asString().equalsIgnoreCase(level);
}

char person() {
	const Common::String name = global(g_running >= 5 ? "gAktPerson" : "gPerson").asString();
	return name.empty() ? 0 : tolower(name[0]);
}

bool happened(const char *event) {
	if (g_running == 2)
		return contains(property("gLevel", phase() == 1 ? "mLevel1" : "mLevel2"), event);
	return contains(property("gLevel", "mLevel"), event);
}

bool clue(int number) {
	return contains(property("gLevelObj", "mClousliste"), Common::String::format("%d", number));
}

bool clue(const char *name) {
	return contains(property("gLevelObj", "mClousliste"), name);
}

bool inBox(const char *thing) {
	return contains(g_running >= 5 ? property("gKisteObj", "mGegenstandListe") : property("gKiste", "mKiste"), thing);
}

static const StepTable &steps() {
	static const StepTable *const tables[] = { &kSteps2, &kSteps3, &kSteps4, &kSteps5, &kSteps6, &kSteps7, &kSteps8, &kSteps9 };
	return *tables[CLIP<int>(g_running, 2, ARRAYSIZE(tables) + 1) - 2];
}

bool hasHints() {
	return g_running == 1 || (g_running > 1 && steps().count);
}

const Hint &currentHint() {
	if (g_running == 1)
		return hint(currentId());
	if (inMovie("intro") || inMovie("ausweis") || global(g_running >= 5 ? "gLevelObj" : "gLevel").type != Director::OBJECT || phase() < 1)
		return hint("anfang");
	const StepTable &table = steps();
	for (uint i = 0; i < table.count; i++) {
		if (table.steps[i].applies())
			return table.steps[i].hint;
	}
	return hint("ende");
}

}

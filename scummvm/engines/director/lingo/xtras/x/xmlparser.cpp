/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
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
 *
 */

#include "common/util.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/x/xmlparser.h"

/**************************************************
 *
 * USED IN:
 * TKKG 7 (the police program for identikit pictures)
 *
 **************************************************/

namespace Director {

const char *XmlParserXtra::xlibName = "XmlParser";
const XlibFileDesc XmlParserXtra::fileNames[] = {
	{ "xmlparser",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				XmlParserXtra::m_new,			 0, 0,	700 },
	{ "parseString",		XmlParserXtra::m_parseString,	 1, 1,	700 },
	{ "getError",			XmlParserXtra::m_getError,		 0, 0,	700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

// The same program registers some more Xtras (files, printing, mail) that it never needs in the game
static BuiltinProto xlibBuiltins[] = {
	{ "dosRegister",			XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ "dosIsFileExist",			XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ "dosDeleteFile",			XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ "dosCopyFile",			XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ "dosReadReg",				XmlParserXtra::m_readReg, -1, 0, 700, HBLTIN },
	{ "dxRegister",				XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ "RegisterDirectEmail",	XmlParserXtra::m_nothing, -1, 0, 700, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static Datum newList(DatumType type) {
	Datum d;
	d.type = type;
	if (type == ARRAY)
		d.u.farr = new FArray;
	else
		d.u.parr = new PArray;
	return d;
}

static Datum symbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static Datum newNode(const Common::String &name) {
	Datum node = newList(PARRAY);
	node.u.parr->arr.push_back(PCell(symbol("name"), Datum(name)));
	node.u.parr->arr.push_back(PCell(symbol("child"), newList(ARRAY)));
	node.u.parr->arr.push_back(PCell(symbol("attributeValue"), newList(PARRAY)));
	return node;
}

static Common::String unescape(const Common::String &s) {
	static const char *const names[][2] = { { "&lt;", "<" }, { "&gt;", ">" }, { "&quot;", "\"" }, { "&apos;", "'" }, { "&amp;", "&" } };
	Common::String result = s;
	for (const auto &n : names)
		Common::replace(result, n[0], n[1]);
	return result;
}

// Elements, attributes and texts, without checks: the files come with the game
static Datum parse(const Common::String &s) {
	Common::Array<Datum> open;
	open.push_back(newNode(""));
	uint i = 0;
	while (i < s.size()) {
		if (s[i] != '<') {
			uint end = i;
			while (end < s.size() && s[end] != '<')
				end++;
			Common::String text(s.c_str() + i, end - i);
			text.trim();
			if (!text.empty()) {
				Datum node = newNode("#text");
				node.u.parr->arr.push_back(PCell(symbol("text"), Datum(unescape(text))));
				open.back().u.parr->arr[1].v.u.farr->arr.push_back(node);
			}
			i = end;
			continue;
		}
		const bool comment = s.size() - i > 4 && s.substr(i, 4) == "<!--";
		uint end = i + 1;
		char quote = 0;
		while (end < s.size() && (quote || s[end] != '>' || (comment && s.substr(end - 2, 2) != "--"))) {
			if (!comment && quote == s[end])
				quote = 0;
			else if (!comment && !quote && (s[end] == '"' || s[end] == '\''))
				quote = s[end];
			end++;
		}
		Common::String tag(s.c_str() + i + 1, MIN<uint>(end, s.size()) - i - 1);
		i = end + 1;
		if (tag.empty() || tag[0] == '!' || tag[0] == '?')
			continue;
		if (tag[0] == '/') {
			if (open.size() > 1)
				open.pop_back();
			continue;
		}
		const bool closed = tag.lastChar() == '/';
		if (closed)
			tag.deleteLastChar();
		uint p = 0;
		while (p < tag.size() && !Common::isSpace(tag[p]))
			p++;
		Datum node = newNode(tag.substr(0, p));
		while (p < tag.size()) {
			while (p < tag.size() && Common::isSpace(tag[p]))
				p++;
			const uint start = p;
			while (p < tag.size() && tag[p] != '=')
				p++;
			Common::String name = tag.substr(start, p - start);
			name.trim();
			while (p < tag.size() && tag[p] != '"' && tag[p] != '\'')
				p++;
			if (p >= tag.size())
				break;
			const char q = tag[p++];
			const uint value = p;
			while (p < tag.size() && tag[p] != q)
				p++;
			node.u.parr->arr[2].v.u.parr->arr.push_back(PCell(Datum(name), Datum(unescape(tag.substr(value, p - value)))));
			p++;
		}
		open.back().u.parr->arr[1].v.u.farr->arr.push_back(node);
		if (!closed)
			open.push_back(node);
	}
	return open[0];
}

XmlParserXtraObject::XmlParserXtraObject(ObjectType ObjectType) :Object<XmlParserXtraObject>("XmlParser") {
	_objType = ObjectType;
	_root = newNode("");
}

bool XmlParserXtraObject::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("name") || propName.equalsIgnoreCase("child");
}

Datum XmlParserXtraObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("child"))
		return _root.u.parr->arr[1].v;
	return Datum(XmlParserXtra::xlibName);
}

void XmlParserXtra::open(ObjectType type, const Common::Path &path) {
	XmlParserXtraObject::initMethods(xlibMethods);
	XmlParserXtraObject *xobj = new XmlParserXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void XmlParserXtra::close(ObjectType type) {
	XmlParserXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void XmlParserXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void XmlParserXtra::m_parseString(int nargs) {
	const Common::String text = g_lingo->pop().asString();
	static_cast<XmlParserXtraObject *>(g_lingo->_state->me.u.obj)->_root = parse(text);
	g_lingo->push(Datum());
}

void XmlParserXtra::m_getError(int nargs) {
	g_lingo->push(Datum());
}

// Only asked for the mail address of the player, until there is an answer
void XmlParserXtra::m_readReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String("-")));
}

void XmlParserXtra::m_nothing(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

}

/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2026 Senfoni Authors
 */

/** \file
 * Shadow roots, slots, and the flat tree, see dom/core/shadow_root.h
 */

#include <stdlib.h>
#include <string.h>

#include <dom/dom.h>

#include "core/document.h"
#include "core/doc_fragment.h"
#include "core/element.h"
#include "core/node.h"
#include "core/shadow_root.h"
#include "core/string.h"
#include "utils/namespace.h"
#include "utils/utils.h"

uint32_t _dom_shadow_roots;

static void destroy(dom_node_internal *node);
static dom_exception copy(dom_node_internal *old, dom_node_internal **copy);

static const struct dom_node_vtable root_vtable = {
	{
		DOM_NODE_EVENT_TARGET_VTABLE
	},
	DOM_NODE_VTABLE
};

static const struct dom_node_protect_vtable root_protect_vtable = {
	destroy, copy
};

/* ── The root ──────────────────────────────────────────────────────────── */

static void free_entries(struct dom_slot_entry *entries, uint32_t n, bool held)
{
	uint32_t i;

	for (i = 0; i < n; i++) {
		if (entries[i].name != NULL)
			dom_string_unref(entries[i].name);
		if (held)
			dom_node_unref(entries[i].slot);
		free(entries[i].nodes);
	}
}

static void destroy(dom_node_internal *node)
{
	struct dom_shadow_root *root = (struct dom_shadow_root *) node;

	free_entries(root->slots, root->n_slots, false);
	free(root->slots);
	/* a slot may be the last to hold what holds this root */
	free_entries(root->told, root->n_told, true);
	free(root->told);
	root->slots = root->told = NULL;
	root->n_slots = root->n_told = 0;
	_dom_shadow_roots--;
	_dom_node_finalise(&root->base);
	free(root);
}

/** A root is not cloned but with its host: see _dom_shadow_root_clone() */
static dom_exception copy(dom_node_internal *old, dom_node_internal **copy)
{
	UNUSED(old);
	UNUSED(copy);

	return DOM_NOT_SUPPORTED_ERR;
}

/** The elements of HTML that may be hosts, beside those of a valid custom
 * name (DOM 4.9, "valid shadow host name") */
static bool may_be_host(const dom_node_internal *node)
{
	static const char * const names[] = {
		"ARTICLE", "ASIDE", "BLOCKQUOTE", "BODY", "DIV", "FOOTER",
		"H1", "H2", "H3", "H4", "H5", "H6", "HEADER", "MAIN", "NAV",
		"P", "SECTION", "SPAN"
	};
	const char *name;
	size_t i;

	if (node->type != DOM_ELEMENT_NODE || node->namespace == NULL ||
			dom_string_isequal(node->namespace,
			dom_namespaces[DOM_NAMESPACE_HTML]) == false)
		return false;
	name = dom_string_data(node->name);
	if (strchr(name, '-') != NULL)
		return true;
	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if (strcasecmp(name, names[i]) == 0)
			return true;
	return false;
}

dom_exception dom_element_attach_shadow(struct dom_node *node, uint32_t flags,
		struct dom_shadow_root **result)
{
	static const char name[] = "#document-fragment";
	dom_node_internal *host = (dom_node_internal *) node;
	struct dom_element *element = (struct dom_element *) node;
	struct dom_shadow_root *root;
	dom_string *str;
	dom_exception err;

	*result = NULL;
	if (may_be_host(host) == false || element->shadow != NULL)
		return DOM_NOT_SUPPORTED_ERR;

	root = calloc(1, sizeof(*root));
	if (root == NULL)
		return DOM_NO_MEM_ERR;
	root->base.base.vtable = &root_vtable;
	root->base.vtable = &root_protect_vtable;

	err = dom_string_create((const uint8_t *) name, SLEN(name), &str);
	if (err != DOM_NO_ERR) {
		free(root);
		return err;
	}
	err = _dom_node_initialise(&root->base, host->owner,
			DOM_DOCUMENT_FRAGMENT_NODE, str, NULL, NULL, NULL);
	dom_string_unref(str);
	if (err != DOM_NO_ERR) {
		free(root);
		return err;
	}
	_dom_shadow_roots++;
	root->flags = flags;
	root->host = host;
	element->shadow = root;		/* takes the reference */
	*result = (struct dom_shadow_root *) dom_node_ref(root);
	return DOM_NO_ERR;
}

void _dom_shadow_root_release(struct dom_shadow_root *root)
{
	root->host = NULL;
	root->assigned = false;
	dom_node_unref(root);
}

dom_exception _dom_shadow_root_clone(dom_node_internal *from,
		dom_node_internal *to)
{
	struct dom_shadow_root *old, *root;
	dom_node_internal *child;
	dom_exception err;

	if (from->type != DOM_ELEMENT_NODE)
		return DOM_NO_ERR;
	old = ((struct dom_element *) from)->shadow;
	if (old == NULL || (old->flags & DOM_SHADOW_CLONABLE) == 0)
		return DOM_NO_ERR;

	err = dom_element_attach_shadow((struct dom_node *) to, old->flags,
			&root);
	if (err != DOM_NO_ERR)
		return err;
	/* whoever has the copy did not declare it */
	for (child = old->base.first_child; child != NULL && err == DOM_NO_ERR;
			child = child->next) {
		dom_node_internal *new_child, *result;

		err = dom_node_clone_node(child, true, (void *) &new_child);
		if (err != DOM_NO_ERR)
			break;
		err = dom_node_append_child(root, new_child, (void *) &result);
		if (err == DOM_NO_ERR)
			dom_node_unref(result);
		dom_node_unref(new_child);
	}
	dom_node_unref(root);
	return err;
}

struct dom_shadow_root *dom_node_shadow_root(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;

	return _dom_shadow_roots != 0 && n->type == DOM_ELEMENT_NODE ?
			((const struct dom_element *) node)->shadow : NULL;
}

struct dom_shadow_root *dom_node_as_shadow_root(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;

	return n->vtable == &root_protect_vtable ?
			(struct dom_shadow_root *) n : NULL;
}

struct dom_node *dom_shadow_root_host(const struct dom_shadow_root *root)
{
	return (struct dom_node *) root->host;
}

uint32_t dom_shadow_root_flags(const struct dom_shadow_root *root)
{
	return root->flags;
}

void dom_shadow_root_clear_flags(struct dom_shadow_root *root, uint32_t flags)
{
	root->flags &= ~flags;
}

/* ── Which tree ────────────────────────────────────────────────────────── */

struct dom_shadow_root *dom_node_containing_shadow_root(
		const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;

	if (_dom_shadow_roots == 0)
		return NULL;
	while (n->parent != NULL)
		n = n->parent;
	return dom_node_as_shadow_root((const struct dom_node *) n);
}

bool dom_node_is_connected(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node, *up;

	while ((up = _dom_node_parent_or_host(n)) != NULL)
		n = up;
	return n->type == DOM_DOCUMENT_NODE;
}

bool dom_node_includes(const struct dom_node *node,
		const struct dom_node *other)
{
	const dom_node_internal *n = (const dom_node_internal *) other;

	while (n != NULL && n != (const dom_node_internal *) node)
		n = _dom_node_parent_or_host(n);
	return n != NULL;
}

struct dom_node *dom_node_next_included(struct dom_node *node,
		const struct dom_node *top)
{
	dom_node_internal *n = (dom_node_internal *) node;
	struct dom_shadow_root *root = dom_node_shadow_root(node);

	if (root != NULL)
		return (struct dom_node *) root;
	if (n->first_child != NULL)
		return (struct dom_node *) n->first_child;
	while (n != NULL && n != (const dom_node_internal *) top) {
		if (n->next != NULL)
			return (struct dom_node *) n->next;
		if (n->parent == NULL) {
			/* a root: its host's own children are next */
			n = _dom_node_parent_or_host(n);
			if (n != NULL && n->first_child != NULL)
				return (struct dom_node *) n->first_child;
		} else {
			n = n->parent;
		}
	}
	return NULL;
}

struct dom_node *dom_node_retarget(struct dom_node *node,
		const struct dom_node *seen_from)
{
	while (node != NULL) {
		struct dom_shadow_root *root =
				dom_node_containing_shadow_root(node);

		if (root == NULL || root->host == NULL || dom_node_includes(
				(struct dom_node *) root, seen_from))
			break;
		node = (struct dom_node *) root->host;
	}
	return node;
}

/* ── Slots ─────────────────────────────────────────────────────────────── */

static bool is_slot(const dom_node_internal *node)
{
	return node->type == DOM_ELEMENT_NODE && node->namespace != NULL &&
			dom_string_byte_length(node->name) == SLEN("SLOT") &&
			memcmp(dom_string_data(node->name), "SLOT",
					SLEN("SLOT")) == 0 &&
			dom_string_isequal(node->namespace,
					dom_namespaces[DOM_NAMESPACE_HTML]);
}

bool dom_html_is_slot(const struct dom_node *node)
{
	return is_slot((const dom_node_internal *) node);
}

/** The value of an attribute, with a reference; NULL for none or for "" */
static dom_string *attribute(dom_node_internal *element, const char *name,
		size_t len)
{
	dom_string *key, *value = NULL;

	if (((struct dom_element *) element)->attributes == NULL ||
			dom_string_create_interned((const uint8_t *) name, len,
					&key) != DOM_NO_ERR)
		return NULL;
	if (dom_element_get_attribute(element, key, &value) != DOM_NO_ERR)
		value = NULL;
	dom_string_unref(key);
	if (value != NULL && dom_string_byte_length(value) == 0) {
		dom_string_unref(value);
		value = NULL;
	}
	return value;
}

static struct dom_slot_entry *find_slot(struct dom_shadow_root *root,
		const dom_string *name)
{
	uint32_t i;

	for (i = 0; i < root->n_slots; i++) {
		const dom_string *other = root->slots[i].name;

		if (name == other || (name != NULL && other != NULL &&
				dom_string_isequal(name, other)))
			return &root->slots[i];
	}
	return NULL;
}

/** The next node of a tree, not going into shadow roots */
static dom_node_internal *next_in_tree(dom_node_internal *n,
		const dom_node_internal *top)
{
	if (n->first_child != NULL)
		return n->first_child;
	while (n != top && n->next == NULL)
		n = n->parent;
	return n == top ? NULL : n->next;
}

/** Find which child of the host goes into which slot (DOM 4.2.2.3) */
static void assign(struct dom_shadow_root *root)
{
	dom_node_internal *n;

	if (root->assigned || root->host == NULL)
		return;

	free_entries(root->slots, root->n_slots, false);
	root->n_slots = 0;
	for (n = &root->base; n != NULL; n = next_in_tree(n, &root->base)) {
		dom_string *name;

		if (is_slot(n) == false)
			continue;
		name = attribute(n, "name", SLEN("name"));
		if (find_slot(root, name) != NULL) {
			if (name != NULL)
				dom_string_unref(name);
			continue;
		}
		if (root->n_slots == root->size_slots) {
			uint32_t size = root->size_slots * 2 + 2;
			struct dom_slot_entry *grown = realloc(root->slots,
					size * sizeof(*grown));

			if (grown == NULL) {
				if (name != NULL)
					dom_string_unref(name);
				break;
			}
			root->slots = grown;
			root->size_slots = size;
		}
		memset(&root->slots[root->n_slots], 0, sizeof(*root->slots));
		root->slots[root->n_slots].name = name;
		root->slots[root->n_slots++].slot = n;
	}

	/* the last such entry's nodes holds nothing: nodes is for told */
	for (n = root->host->first_child; n != NULL; n = n->next) {
		struct dom_slot_entry *entry;
		dom_string *name = NULL;

		n->assigned_slot = NULL;
		if (n->type == DOM_ELEMENT_NODE)
			name = attribute(n, "slot", SLEN("slot"));
		else if (n->type != DOM_TEXT_NODE &&
				n->type != DOM_CDATA_SECTION_NODE)
			continue;
		entry = find_slot(root, name);
		if (entry != NULL) {
			n->assigned_slot = entry->slot;
			entry->n_nodes++;
		}
		if (name != NULL)
			dom_string_unref(name);
	}
	root->assigned = true;
}

/** What is assigned may be another now */
static void outdate(struct dom_shadow_root *root)
{
	dom_document *doc = root->base.owner;

	root->assigned = false;
	if (root->telling == false && doc != NULL && doc->dei.slots != NULL) {
		root->telling = true;
		doc->dei.slots(root, doc->dei.slots_pw);
	}
}

void _dom_shadow_child_changed(dom_node_internal *parent,
		dom_node_internal *child)
{
	struct dom_shadow_root *root;
	dom_node_internal *n;

	if (_dom_shadow_roots == 0 || child->type == DOM_ATTRIBUTE_NODE)
		return;
	root = dom_node_shadow_root((struct dom_node *) parent);
	if (root != NULL)
		outdate(root);

	for (n = child; n != NULL; n = next_in_tree(n, child))
		if (is_slot(n))
			break;
	if (n == NULL && is_slot(parent) == false)
		return;
	root = dom_node_containing_shadow_root((struct dom_node *) parent);
	if (root != NULL)
		outdate(root);
}

void _dom_shadow_attribute_changed(struct dom_element *element,
		dom_string *name)
{
	dom_node_internal *node = (dom_node_internal *) element;
	struct dom_shadow_root *root;
	const char *data;

	if (_dom_shadow_roots == 0 || node->parent == NULL ||
			dom_string_byte_length(name) != 4)
		return;
	data = dom_string_data(name);
	if (memcmp(data, "slot", 4) == 0) {
		root = dom_node_shadow_root((struct dom_node *) node->parent);
		if (root != NULL)
			outdate(root);
	} else if (memcmp(data, "name", 4) == 0 && is_slot(node)) {
		root = dom_node_containing_shadow_root(
				(struct dom_node *) node);
		if (root != NULL)
			outdate(root);
	}
}

static dom_node_internal *assigned_slot(const dom_node_internal *node)
{
	struct dom_shadow_root *root;

	if (node->parent == NULL || node->type == DOM_ATTRIBUTE_NODE)
		return NULL;
	root = dom_node_shadow_root((struct dom_node *) node->parent);
	if (root == NULL)
		return NULL;
	assign(root);
	return node->assigned_slot;
}

struct dom_node *dom_node_assigned_slot(const struct dom_node *node)
{
	return (struct dom_node *) assigned_slot(
			(const dom_node_internal *) node);
}

struct dom_node *dom_slot_first_assigned(const struct dom_node *slot)
{
	struct dom_shadow_root *root;
	dom_node_internal *n = NULL;
	uint32_t i;

	if (_dom_shadow_roots == 0 || dom_html_is_slot(slot) == false)
		return NULL;
	root = dom_node_containing_shadow_root(slot);
	if (root == NULL || root->host == NULL)
		return NULL;
	assign(root);
	for (i = 0; i < root->n_slots; i++) {
		if (root->slots[i].slot == (const dom_node_internal *) slot) {
			if (root->slots[i].n_nodes != 0)
				n = root->host->first_child;
			break;
		}
	}
	while (n != NULL && n->assigned_slot !=
			(const dom_node_internal *) slot)
		n = n->next;
	return (struct dom_node *) n;
}

struct dom_node *dom_slot_next_assigned(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;
	const dom_node_internal *slot = assigned_slot(n);

	if (slot == NULL)
		return NULL;
	for (n = n->next; n != NULL && n->assigned_slot != slot; n = n->next)
		;
	return (struct dom_node *) n;
}

void dom_document_set_slots_handler(struct dom_document *doc,
		dom_document_slots_handler handler, void *pw)
{
	doc->dei.slots = handler;
	doc->dei.slots_pw = pw;
}

static const struct dom_slot_entry *find_told(const struct dom_slot_entry *told,
		uint32_t n, const dom_node_internal *slot)
{
	uint32_t i;

	for (i = 0; i < n; i++)
		if (told[i].slot == slot)
			return &told[i];
	return NULL;
}

void dom_shadow_root_changed_slots(struct dom_shadow_root *root,
		void (*found)(struct dom_node *slot, void *pw), void *pw)
{
	struct dom_slot_entry *before = root->told, *now;
	uint32_t n_before = root->n_told, n, i;
	dom_node_internal **changed;
	uint32_t n_changed = 0;

	root->telling = false;
	dom_node_ref(root);
	assign(root);

	n = root->host != NULL ? root->n_slots : 0;
	now = calloc(n + 1, sizeof(*now));
	changed = calloc(n + n_before + 1, sizeof(*changed));
	if (now == NULL || changed == NULL) {
		free(now);
		free(changed);
		dom_node_unref(root);
		return;
	}
	for (i = 0; i < n; i++) {
		const struct dom_slot_entry *old;
		struct dom_node *node;

		now[i].slot = (dom_node_internal *) dom_node_ref(
				root->slots[i].slot);
		if (root->slots[i].n_nodes != 0)
			now[i].nodes = calloc(root->slots[i].n_nodes,
					sizeof(*now[i].nodes));
		for (node = now[i].nodes != NULL ? dom_slot_first_assigned(
				(struct dom_node *) now[i].slot) : NULL;
				node != NULL && now[i].n_nodes <
				root->slots[i].n_nodes;
				node = dom_slot_next_assigned(node))
			now[i].nodes[now[i].n_nodes++] =
					(dom_node_internal *) node;

		old = find_told(before, n_before, now[i].slot);
		if (now[i].n_nodes != (old != NULL ? old->n_nodes : 0) ||
				(now[i].n_nodes != 0 && memcmp(now[i].nodes,
				old->nodes, now[i].n_nodes *
				sizeof(*now[i].nodes)) != 0))
			changed[n_changed++] = (dom_node_internal *)
					dom_node_ref(now[i].slot);
	}
	for (i = 0; i < n_before; i++) {
		if (before[i].n_nodes != 0 &&
				find_told(now, n, before[i].slot) == NULL)
			changed[n_changed++] = (dom_node_internal *)
					dom_node_ref(before[i].slot);
	}
	root->told = now;
	root->n_told = n;
	free_entries(before, n_before, true);
	free(before);

	for (i = 0; i < n_changed; i++) {
		found((struct dom_node *) changed[i], pw);
		dom_node_unref(changed[i]);
	}
	free(changed);
	dom_node_unref(root);
}

/* ── The flat tree ─────────────────────────────────────────────────────── */

struct dom_node *dom_node_flat_parent(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;
	dom_node_internal *parent = n->parent;

	if (parent != NULL && _dom_shadow_roots != 0 &&
			n->type != DOM_ATTRIBUTE_NODE) {
		struct dom_shadow_root *root = dom_node_as_shadow_root(
				(struct dom_node *) parent);

		if (root != NULL)
			parent = root->host;
		else if (dom_node_shadow_root((struct dom_node *) parent) !=
				NULL)
			parent = assigned_slot(n);
		else if (dom_slot_first_assigned((struct dom_node *) parent) !=
				NULL)
			parent = NULL;
	}
	if (parent != NULL)
		dom_node_ref(parent);
	return (struct dom_node *) parent;
}

struct dom_node *dom_node_flat_first_child(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;
	struct dom_node *child = (struct dom_node *) n->first_child;
	struct dom_node *assigned;

	if (_dom_shadow_roots != 0 && n->type == DOM_ELEMENT_NODE) {
		struct dom_shadow_root *root = dom_node_shadow_root(node);

		if (root != NULL) {
			child = (struct dom_node *) root->base.first_child;
		} else {
			assigned = dom_slot_first_assigned(node);
			if (assigned != NULL)
				child = assigned;
		}
	}
	if (child != NULL)
		dom_node_ref(child);
	return child;
}

struct dom_node *dom_node_flat_next_sibling(const struct dom_node *node)
{
	const dom_node_internal *n = (const dom_node_internal *) node;
	struct dom_node *next;

	if (n->type == DOM_ATTRIBUTE_NODE)
		return NULL;
	next = n->parent != NULL && dom_node_shadow_root(
			(struct dom_node *) n->parent) != NULL ?
			dom_slot_next_assigned(node) :
			(struct dom_node *) n->next;
	if (next != NULL)
		dom_node_ref(next);
	return next;
}

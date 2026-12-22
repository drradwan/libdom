/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2026 Senfoni Authors
 */

#ifndef dom_internal_core_shadow_root_h_
#define dom_internal_core_shadow_root_h_

#include <dom/core/shadow_root.h>

#include "core/node.h"

struct dom_element;

/** A slot, or what one had when its changes were last asked for */
struct dom_slot_entry {
	dom_string *name;
	dom_node_internal *slot;
	dom_node_internal **nodes;	/**< Only to compare, may be gone */
	uint32_t n_nodes;
};

struct dom_shadow_root {
	dom_node_internal base;		/**< Base node */

	dom_node_internal *host;	/**< Which keeps us; NULL once gone */
	uint32_t flags;

	/** The first slot of each name. This, and assigned_slot of the host's
	 * children, holds while assigned is set. */
	struct dom_slot_entry *slots;
	uint32_t n_slots, size_slots;
	bool assigned;

	/** As dom_shadow_root_changed_slots() last found them, the slots with
	 * a reference */
	struct dom_slot_entry *told;
	uint32_t n_told;
	bool telling;			/**< The handler was called */
};

/** How many there are; most documents have none, and pay nothing */
extern uint32_t _dom_shadow_roots;

/** The parent of a node, or the host of a root */
static inline dom_node_internal *_dom_node_parent_or_host(
		const dom_node_internal *node)
{
	if (node->parent != NULL || _dom_shadow_roots == 0)
		return node->parent;
	return (dom_node_internal *) (dom_node_as_shadow_root(
			(const struct dom_node *) node) != NULL ?
			((const struct dom_shadow_root *) node)->host : NULL);
}

/** The children of a node changed: child came or goes */
void _dom_shadow_child_changed(dom_node_internal *parent,
		dom_node_internal *child);

/** An attribute of an element is another now */
void _dom_shadow_attribute_changed(struct dom_element *element,
		dom_string *name);

/** The host goes */
void _dom_shadow_root_release(struct dom_shadow_root *root);

/** Give a copy of a host a copy of its root, if that is to be */
dom_exception _dom_shadow_root_clone(dom_node_internal *from,
		dom_node_internal *to);

#endif

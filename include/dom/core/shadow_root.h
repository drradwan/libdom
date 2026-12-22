/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2026 Senfoni Authors
 */

/** \file
 * Shadow roots, slots, and the flat tree (DOM 4.2.2, 4.8; CSS Scoping 3.4)
 *
 * A shadow root is a document fragment that an element, its host, keeps. It
 * is no child of the host and has no parent: what walks the document does not
 * come into it. What is shown is the flat tree: a host has the children of its
 * root in the place of its own, and a slot those of the host's children that
 * are assigned to it.
 */

#ifndef dom_core_shadow_root_h_
#define dom_core_shadow_root_h_

#include <stdbool.h>
#include <stdint.h>

#include <dom/core/exceptions.h>

struct dom_document;
struct dom_node;
struct dom_string;

typedef struct dom_shadow_root dom_shadow_root;

/** What a shadow root was made with */
typedef enum {
	DOM_SHADOW_CLOSED          = 1 << 0,	/**< Else it is open */
	DOM_SHADOW_DELEGATES_FOCUS = 1 << 1,
	DOM_SHADOW_CLONABLE        = 1 << 2,
	DOM_SHADOW_SERIALIZABLE    = 1 << 3,
	/** By markup; attachShadow() of the same mode may take it over */
	DOM_SHADOW_DECLARATIVE     = 1 << 4
} dom_shadow_flags;

/**
 * Give an element a shadow root (DOM 4.8, "attach a shadow root")
 *
 * \param host   The element
 * \param flags  Of dom_shadow_flags
 * \param root   Updated to the root, with a reference for the caller
 * \return DOM_NO_ERR on success, DOM_NOT_SUPPORTED_ERR if the element can
 *         have none or has one.
 */
dom_exception dom_element_attach_shadow(struct dom_node *host, uint32_t flags,
		struct dom_shadow_root **root);

/** The shadow root of a node, without a reference; NULL if it has none */
struct dom_shadow_root *dom_node_shadow_root(const struct dom_node *node);

/** A node as the shadow root it is, or NULL */
struct dom_shadow_root *dom_node_as_shadow_root(const struct dom_node *node);

/** The host, without a reference; NULL if it is gone */
struct dom_node *dom_shadow_root_host(const struct dom_shadow_root *root);

uint32_t dom_shadow_root_flags(const struct dom_shadow_root *root);

/** Take a flag away, as DOM_SHADOW_DECLARATIVE once a script has the root */
void dom_shadow_root_clear_flags(struct dom_shadow_root *root, uint32_t flags);

/** The shadow root whose tree a node is in, without a reference, or NULL */
struct dom_shadow_root *dom_node_containing_shadow_root(
		const struct dom_node *node);

/** Whether a node is in the document, by way of hosts too */
bool dom_node_is_connected(const struct dom_node *node);

/**
 * Whether a node is another, or that is below it, by way of hosts too
 * (DOM 4.8, "shadow-including inclusive ancestor")
 */
bool dom_node_includes(const struct dom_node *node,
		const struct dom_node *other);

/**
 * The node after one in shadow-including tree order: a host's root comes
 * right after it (DOM 4.8)
 *
 * \param node  A node, without a reference
 * \param top   The node to stay in
 * \return the next one, without a reference, or NULL
 */
struct dom_node *dom_node_next_included(struct dom_node *node,
		const struct dom_node *top);

/**
 * What an event target looks like from the tree of another node
 * (DOM 4.8, "retarget")
 *
 * \return the node, or a host around it; without a reference
 */
struct dom_node *dom_node_retarget(struct dom_node *node,
		const struct dom_node *seen_from);

/* ── Slots ─────────────────────────────────────────────────────────────── */

/** Whether a node is an HTML slot element */
bool dom_html_is_slot(const struct dom_node *node);

/** The slot a node is assigned to, without a reference, or NULL */
struct dom_node *dom_node_assigned_slot(const struct dom_node *node);

/**
 * The nodes assigned to a slot, in order: the first of them, or the one after
 * another; without a reference
 */
struct dom_node *dom_slot_first_assigned(const struct dom_node *slot);
struct dom_node *dom_slot_next_assigned(const struct dom_node *node);

/**
 * Called when slots of a root may have got other nodes
 *
 * It is not called again for the root before dom_shadow_root_changed_slots().
 */
typedef void (*dom_document_slots_handler)(struct dom_shadow_root *root,
		void *pw);
void dom_document_set_slots_handler(struct dom_document *doc,
		dom_document_slots_handler handler, void *pw);

/**
 * Go through the slots whose nodes are others than the last time
 *
 * \param found  Called for each slot, which has a reference for the time
 */
void dom_shadow_root_changed_slots(struct dom_shadow_root *root,
		void (*found)(struct dom_node *slot, void *pw), void *pw);

/* ── The flat tree ─────────────────────────────────────────────────────── */

/*
 * Each gives a reference to the caller, as dom_node_get_parent_node() and its
 * like do. A node that is not in the flat tree has no parent there: a child
 * of a host that is in no slot, or of a slot that has other nodes.
 */
struct dom_node *dom_node_flat_parent(const struct dom_node *node);
struct dom_node *dom_node_flat_first_child(const struct dom_node *node);
struct dom_node *dom_node_flat_next_sibling(const struct dom_node *node);

#endif

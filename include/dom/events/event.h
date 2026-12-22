/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 Bo Yang <struggleyb.nku@gmail.com>
 */

#ifndef dom_events_event_h_
#define dom_events_event_h_

#include <stdbool.h>
#include <stdint.h>
#include <dom/core/exceptions.h>
#include <dom/core/string.h>
#include <dom/events/event_target.h>

typedef enum {
	DOM_CAPTURING_PHASE = 1,
	DOM_AT_TARGET       = 2,
	DOM_BUBBLING_PHASE  = 3 
} dom_event_flow_phase;

typedef struct dom_event dom_event;

/** Which of the structures an event is */
typedef enum {
	DOM_EVENT_KIND_PLAIN = 0,
	DOM_EVENT_KIND_UI,
	DOM_EVENT_KIND_KEYBOARD,
	DOM_EVENT_KIND_MOUSE,
	DOM_EVENT_KIND_MUTATION
} dom_event_kind;

dom_event_kind dom_event_get_kind(const dom_event *evt);

/**
 * Whether an event comes out of the shadow tree it is dispatched in. Events
 * of the user, which have a kind for that, do unless it is said otherwise.
 */
bool dom_event_is_composed(const dom_event *evt);
void dom_event_set_composed(dom_event *evt, bool composed);

/**
 * What else an event is about, e.g. where the focus goes. It is not told to
 * those for whom that and the target are in one host. Without a reference.
 */
dom_event_target *dom_event_get_related(dom_event *evt);
void dom_event_set_related(dom_event *evt, dom_event_target *related);

struct dom_node;

/**
 * The path of an event that is being dispatched, without what the current
 * target cannot know of
 *
 * \param nodes  Updated to an array to free(); the nodes have no reference
 * \return their number
 */
uint32_t dom_event_get_path(dom_event *evt, struct dom_node ***nodes);

/** Whether stopPropagation, or stopImmediatePropagation, was called */
bool dom_event_is_stopped(const dom_event *evt);
bool dom_event_is_stopped_now(const dom_event *evt);

/**
 * Dispatch an event to a target that is not a node
 *
 * \param evt      The event
 * \param handler  Called once, with the event at its target
 * \param pw       Passed to handler
 * \param success  Updated with whether the default was not prevented
 * \return DOM_NO_ERR, or DOM_DISPATCH_REQUEST_ERR if evt is in dispatch.
 */
dom_exception dom_event_dispatch_to_handler(dom_event *evt,
		void (*handler)(dom_event *evt, void *pw), void *pw,
		bool *success);

/* The ref/unref methods define */
void _dom_event_ref(dom_event *evt);
#define dom_event_ref(n) _dom_event_ref((dom_event *) (n))
void _dom_event_unref(dom_event *evt);
#define dom_event_unref(n) _dom_event_unref((dom_event *) (n))

dom_exception _dom_event_create(dom_event **evt);
#define dom_event_create(n) _dom_event_create((dom_event **) (n))

dom_exception _dom_event_get_type(dom_event *evt, dom_string **type);
#define dom_event_get_type(e, t) _dom_event_get_type((dom_event *) (e), \
		(dom_string **) (t))

dom_exception _dom_event_get_target(dom_event *evt, dom_event_target **target);
#define dom_event_get_target(e, t) _dom_event_get_target((dom_event *) (e), \
		(dom_event_target **) (t))

dom_exception _dom_event_get_current_target(dom_event *evt,
		dom_event_target **current);
#define dom_event_get_current_target(e, c) _dom_event_get_current_target(\
		(dom_event *) (e), (dom_event_target **) (c))

dom_exception _dom_event_get_event_phase(dom_event *evt,
		dom_event_flow_phase *phase);
#define dom_event_get_event_phase(e, p) _dom_event_get_event_phase(	\
		(dom_event *) (e), (dom_event_flow_phase *) (p))

dom_exception _dom_event_get_bubbles(dom_event *evt, bool *bubbles);
#define dom_event_get_bubbles(e, b) _dom_event_get_bubbles((dom_event *) (e), \
		(bool *) (b))

dom_exception _dom_event_get_cancelable(dom_event *evt, bool *cancelable);
#define dom_event_get_cancelable(e, c) _dom_event_get_cancelable(\
		(dom_event *) (e), (bool *) (c))

dom_exception _dom_event_get_timestamp(dom_event *evt,
		unsigned int *timestamp);
#define dom_event_get_timestamp(e, t) _dom_event_get_timestamp(\
		(dom_event *) (e), (unsigned int *) (t))

dom_exception _dom_event_stop_propagation(dom_event *evt);
#define dom_event_stop_propagation(e) _dom_event_stop_propagation(\
		(dom_event *) (e))

dom_exception _dom_event_prevent_default(dom_event *evt);
#define dom_event_prevent_default(e) _dom_event_prevent_default(\
		(dom_event *) (e))

dom_exception _dom_event_init(dom_event *evt, dom_string *type, 
		bool bubble, bool cancelable);
#define dom_event_init(e, t, b, c) _dom_event_init((dom_event *) (e), \
		(dom_string *) (t), (bool) (b), (bool) (c))

dom_exception _dom_event_get_namespace(dom_event *evt,
		dom_string **namespace);
#define dom_event_get_namespace(e, n) _dom_event_get_namespace(\
		(dom_event *) (e), (dom_string **) (n))

dom_exception _dom_event_is_custom(dom_event *evt, bool *custom);
#define dom_event_is_custom(e, c) _dom_event_is_custom((dom_event *) (e), \
		(bool *) (c))
	
dom_exception _dom_event_stop_immediate_propagation(dom_event *evt);
#define dom_event_stop_immediate_propagation(e)  \
		_dom_event_stop_immediate_propagation((dom_event *) (e))

dom_exception _dom_event_is_default_prevented(dom_event *evt, bool *prevented);
#define dom_event_is_default_prevented(e, p) \
		_dom_event_is_default_prevented((dom_event *) (e), (bool *) (p))

dom_exception _dom_event_init_ns(dom_event *evt, dom_string *namespace,
		dom_string *type, bool bubble, bool cancelable);
#define dom_event_init_ns(e, n, t, b, c) _dom_event_init_ns( \
		(dom_event *) (e), (dom_string *) (n), \
		(dom_string *) (t), (bool) (b), (bool) (c))

dom_exception _dom_event_in_dispatch(dom_event *evt, bool *result);
#define dom_event_in_dispatch(e,r) _dom_event_in_dispatch(	\
		(dom_event *) (e), (bool *) (r))

dom_exception _dom_event_is_initialised(dom_event *evt, bool *result);
#define dom_event_is_initialised(e,r) _dom_event_is_initialised(	\
		(dom_event *) (e), (bool *) (r))

dom_exception _dom_event_get_is_trusted(dom_event *evt, bool *result);
#define dom_event_get_is_trusted(e,r) _dom_event_get_is_trusted(	\
		(dom_event *) (e), (bool *) (r))

dom_exception _dom_event_set_is_trusted(dom_event *evt, bool trusted);
#define dom_event_set_is_trusted(e,t) _dom_event_set_is_trusted(	\
		(dom_event *) (e), (bool) (t))

#endif

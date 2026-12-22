/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2026 Senfoni Authors
 */

#ifndef dom_html_template_element_h_
#define dom_html_template_element_h_

#include <stdbool.h>

#include <dom/core/exceptions.h>

struct dom_node;
struct dom_document_fragment;

/** Whether a node is an HTML template element */
bool dom_html_is_template(struct dom_node *node);

/**
 * Get the contents of a template element (HTML 4.12.3)
 *
 * The contents are kept apart from the children: they are not part of the
 * document. The parser puts what a template holds there, and a copy of the
 * element has a copy of them.
 *
 * \param node    A template element, see dom_html_is_template()
 * \param result  Updated to the contents, with a reference for the caller
 * \return DOM_NO_ERR on success, appropriate dom_exception on failure.
 */
dom_exception dom_html_template_element_get_content(struct dom_node *node,
		struct dom_document_fragment **result);

/** Whether a node is in what a template holds, which does nothing (HTML
 * 4.12.3) */
bool dom_node_is_in_template(struct dom_node *node);

/**
 * Have what a template holds be another fragment, as the shadow root that the
 * parser made of it
 */
dom_exception dom_html_template_element_set_content(struct dom_node *node,
		struct dom_document_fragment *content);

#endif

/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2026 Senfoni Authors
 */

#include <string.h>

#include <dom/dom.h>
#include <dom/html/html_template_element.h>

#include "core/document.h"
#include "core/node.h"
#include "core/string.h"
#include "utils/namespace.h"
#include "utils/utils.h"

/* Documented in dom/html/html_template_element.h */
bool dom_html_is_template(struct dom_node *node)
{
	dom_node_internal *n = (dom_node_internal *) node;

	return n->type == DOM_ELEMENT_NODE && n->namespace != NULL &&
			dom_string_byte_length(n->name) == SLEN("TEMPLATE") &&
			memcmp(dom_string_data(n->name), "TEMPLATE",
					SLEN("TEMPLATE")) == 0 &&
			dom_string_isequal(n->namespace,
					dom_namespaces[DOM_NAMESPACE_HTML]);
}

static void content_handler(dom_node_operation operation, dom_string *key,
		void *data, struct dom_node *src, struct dom_node *dst)
{
	dom_node *copy;
	void *old;

	UNUSED(src);

	if (operation == DOM_NODE_DELETED) {
		dom_node_unref(data);
	} else if (operation == DOM_NODE_CLONED && dom_node_clone_node(data,
			true, &copy) == DOM_NO_ERR) {
		if (dom_node_set_user_data(dst, key, copy, content_handler,
				&old) != DOM_NO_ERR)
			dom_node_unref(copy);
	}
}

static dom_exception content_key(dom_string **key)
{
	static const char name[] = "__libdom_template_content";

	return dom_string_create_interned((const uint8_t *) name, SLEN(name),
			key);
}

/* Documented in dom/html/html_template_element.h */
dom_exception dom_html_template_element_set_content(struct dom_node *node,
		struct dom_document_fragment *content)
{
	dom_exception err;
	dom_string *key;
	void *old = NULL;

	err = content_key(&key);
	if (err != DOM_NO_ERR)
		return err;
	err = dom_node_set_user_data(node, key, dom_node_ref(content),
			content_handler, &old);
	if (err != DOM_NO_ERR)
		dom_node_unref(content);
	else if (old != NULL)
		dom_node_unref(old);
	dom_string_unref(key);
	return err;
}

/* Documented in dom/html/html_template_element.h */
dom_exception dom_html_template_element_get_content(struct dom_node *node,
		struct dom_document_fragment **result)
{
	dom_document_fragment *content = NULL;
	dom_exception err;
	dom_string *key;
	void *old;

	err = content_key(&key);
	if (err != DOM_NO_ERR)
		return err;

	err = dom_node_get_user_data(node, key, &content);
	if (err == DOM_NO_ERR && content == NULL) {
		err = dom_document_create_document_fragment(
				dom_node_get_owner(node), &content);
		if (err == DOM_NO_ERR) {
			err = dom_node_set_user_data(node, key, content,
					content_handler, &old);
			if (err == DOM_NO_ERR)
				/* itself, to be known by */
				dom_node_set_user_data(content, key, content,
						NULL, &old);
			else
				dom_node_unref(content);
		}
	}
	dom_string_unref(key);

	if (err == DOM_NO_ERR)
		*result = (dom_document_fragment *) dom_node_ref(content);
	return err;
}

/* Documented in dom/html/html_template_element.h */
bool dom_node_is_in_template(struct dom_node *node)
{
	dom_node_internal *top = (dom_node_internal *) node;
	dom_string *key;
	void *mark = NULL;

	while (top->parent != NULL)
		top = top->parent;
	if (top->type != DOM_DOCUMENT_FRAGMENT_NODE ||
			content_key(&key) != DOM_NO_ERR)
		return false;
	dom_node_get_user_data(top, key, &mark);
	dom_string_unref(key);
	return mark == top;
}

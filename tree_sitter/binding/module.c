#include "types.h"

extern PyType_Spec language_type_spec;
extern PyType_Spec lookahead_iterator_type_spec;
extern PyType_Spec node_type_spec;
extern PyType_Spec parser_type_spec;
extern PyType_Spec point_type_spec;
extern PyType_Spec query_cursor_type_spec;
extern PyType_Spec query_predicate_anyof_type_spec;
extern PyType_Spec query_predicate_eq_capture_type_spec;
extern PyType_Spec query_predicate_eq_string_type_spec;
extern PyType_Spec query_predicate_generic_type_spec;
extern PyType_Spec query_predicate_match_type_spec;
extern PyType_Spec query_type_spec;
extern PyType_Spec range_type_spec;
extern PyType_Spec tree_cursor_type_spec;
extern PyType_Spec tree_type_spec;

#define ADD_TYPE_SPEC(field, name, base)                                                           \
    do {                                                                                           \
        state->field =                                                                             \
            (PyTypeObject *)PyType_FromModuleAndSpec(module, &field##_spec, (PyObject *)(base));   \
        if (state->field == NULL ||                                                                \
            PyModule_AddObjectRef(module, #name, (PyObject *)state->field) < 0) {                  \
            return -1;                                                                             \
        }                                                                                          \
    } while (0)

static inline PyObject *import_attribute(const char *mod, const char *attr) {
    PyObject *module = PyImport_ImportModule(mod);
    if (module == NULL) {
        return NULL;
    }
    PyObject *import = PyObject_GetAttrString(module, attr);
    Py_DECREF(module);
    return import;
}

static int module_traverse(PyObject *self, visitproc visit, void *arg) {
    ModuleState *state = PyModule_GetState(self);
    Py_VISIT(state->language_type);
    Py_VISIT(state->log_type_type);
    Py_VISIT(state->lookahead_iterator_type);
    Py_VISIT(state->node_type);
    Py_VISIT(state->parser_type);
    Py_VISIT(state->point_type);
    Py_VISIT(state->query_cursor_type);
    Py_VISIT(state->query_predicate_anyof_type);
    Py_VISIT(state->query_predicate_eq_capture_type);
    Py_VISIT(state->query_predicate_eq_string_type);
    Py_VISIT(state->query_predicate_generic_type);
    Py_VISIT(state->query_predicate_match_type);
    Py_VISIT(state->query_type);
    Py_VISIT(state->range_type);
    Py_VISIT(state->tree_cursor_type);
    Py_VISIT(state->tree_type);
    Py_VISIT(state->query_error);
    Py_VISIT(state->re_compile);
    return 0;
}

static int module_clear(PyObject *self) {
    ModuleState *state = PyModule_GetState(self);
    Py_CLEAR(state->language_type);
    Py_CLEAR(state->log_type_type);
    Py_CLEAR(state->lookahead_iterator_type);
    Py_CLEAR(state->node_type);
    Py_CLEAR(state->parser_type);
    Py_CLEAR(state->point_type);
    Py_CLEAR(state->query_cursor_type);
    Py_CLEAR(state->query_predicate_anyof_type);
    Py_CLEAR(state->query_predicate_eq_capture_type);
    Py_CLEAR(state->query_predicate_eq_string_type);
    Py_CLEAR(state->query_predicate_generic_type);
    Py_CLEAR(state->query_predicate_match_type);
    Py_CLEAR(state->query_type);
    Py_CLEAR(state->range_type);
    Py_CLEAR(state->tree_cursor_type);
    Py_CLEAR(state->tree_type);
    Py_CLEAR(state->query_error);
    Py_CLEAR(state->re_compile);
    return 0;
}

static void module_free(void *self) {
    ModuleState *state = PyModule_GetState((PyObject *)self);
    ts_tree_cursor_delete(&state->default_cursor);
    (void)module_clear((PyObject *)self);
}

static int module_exec(PyObject *module) {
    ModuleState *state = PyModule_GetState(module);

    ts_set_allocator(PyMem_RawMalloc, PyMem_RawCalloc, PyMem_RawRealloc, PyMem_RawFree);

    ADD_TYPE_SPEC(language_type, Language, NULL);
    ADD_TYPE_SPEC(lookahead_iterator_type, LookaheadIterator, NULL);
    ADD_TYPE_SPEC(node_type, Node, NULL);
    ADD_TYPE_SPEC(parser_type, Parser, NULL);
    ADD_TYPE_SPEC(point_type, Point, &PyTuple_Type);
    ADD_TYPE_SPEC(query_predicate_anyof_type, QueryPredicateAnyof, NULL);
    ADD_TYPE_SPEC(query_predicate_eq_capture_type, QueryPredicateEqCapture, NULL);
    ADD_TYPE_SPEC(query_predicate_eq_string_type, QueryPredicateEqString, NULL);
    ADD_TYPE_SPEC(query_predicate_generic_type, QueryPredicateGeneric, NULL);
    ADD_TYPE_SPEC(query_predicate_match_type, QueryPredicateMatch, NULL);
    ADD_TYPE_SPEC(query_type, Query, NULL);
    ADD_TYPE_SPEC(query_cursor_type, QueryCursor, NULL);
    ADD_TYPE_SPEC(range_type, Range, NULL);
    ADD_TYPE_SPEC(tree_cursor_type, TreeCursor, NULL);
    ADD_TYPE_SPEC(tree_type, Tree, NULL);

    state->query_error = PyErr_NewExceptionWithDoc(
        "tree_sitter.QueryError",
        PyDoc_STR("An error that occurred while attempting to create a :class:`Query`."),
        PyExc_ValueError, NULL);
    if (state->query_error == NULL ||
        PyModule_AddObjectRef(module, "QueryError", state->query_error) < 0) {
        return -1;
    }

    state->re_compile = import_attribute("re", "compile");
    if (state->re_compile == NULL) {
        return -1;
    }

    PyObject *int_enum = import_attribute("enum", "IntEnum");
    if (int_enum == NULL) {
        return -1;
    }
    state->log_type_type = (PyTypeObject *)PyObject_CallFunction(
        int_enum, "s{sisi}", "LogType", "PARSE", TSLogTypeParse, "LEX", TSLogTypeLex);
    Py_DECREF(int_enum);
    if (state->log_type_type == NULL ||
        PyModule_AddObjectRef(module, "LogType", (PyObject *)state->log_type_type) < 0) {
        return -1;
    };

    if (PyModule_AddIntConstant(module, "LANGUAGE_VERSION", TREE_SITTER_LANGUAGE_VERSION) < 0 ||
        PyModule_AddIntConstant(module, "MIN_COMPATIBLE_LANGUAGE_VERSION",
                                TREE_SITTER_MIN_COMPATIBLE_LANGUAGE_VERSION) < 0 ||
        PyModule_AddStringConstant(module, "__version__", TS_PYTS_VERSION) < 0) {
        return -1;
    }

    return 0;
}

static PyModuleDef_Slot module_slots[] = {
    {Py_mod_exec, module_exec},
#if PY_MINOR_VERSION >= 12
    {Py_mod_multiple_interpreters, Py_MOD_PER_INTERPRETER_GIL_SUPPORTED},
#endif
#if PY_MINOR_VERSION >= 13
    {Py_mod_gil, Py_MOD_GIL_USED},
#endif
    {0, NULL},
};

static struct PyModuleDef module_definition = {
    .m_base = PyModuleDef_HEAD_INIT,
    .m_name = "_binding",
    .m_doc = NULL,
    .m_size = sizeof(ModuleState),
    .m_slots = module_slots,
    .m_traverse = module_traverse,
    .m_clear = module_clear,
    .m_free = module_free,
};

PyMODINIT_FUNC PyInit__binding(void) { return PyModuleDef_Init(&module_definition); }

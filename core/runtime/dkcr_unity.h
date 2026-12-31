// Country-Box: Returns HD's Unity objects seen from the host: calls into the game's managed methods, strings, types, labels.
// Game thread only.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "host.h"

// IL2CPP objects
#define OBJ_CLASS 0x0
#define CLASS_NAME 0x10
#define CLASS_BYVAL_ARG 0x20     // Il2CppClass.byval_arg: the Il2CppType a RuntimeTypeHandle holds
#define CLASS_ELEMENT 0x40       // Il2CppClass.element_class of an array's class
#define CLASS_PARENT 0x58        // Il2CppClass.parent
#define ARRAY_LEN 0x18
#define ARRAY_DATA 0x20
#define LIST_ITEMS 0x10
#define LIST_SIZE 0x18
#define STRING_LEN 0x10
#define STRING_CHARS 0x14
// LocalizationTarget
#define LT_TEXTS 0x20            // List<TMP_Text> m_textsToLocalize
#define LT_PREDEFINED_KEY 0x48
#define LT_CURRENT_KEY 0x58

void unity_init(uint64_t main_base);
// The method at main+off with n managed arguments (at most 3).
uint64_t unity_call(Cpu *c, uint64_t off, int n, uint64_t a0, uint64_t a1, uint64_t a2);
int unity_ok(uint64_t p);                                       // a plausible managed pointer
int unity_alive(uint64_t obj);                                  // a UnityEngine.Object the engine has not destroyed
const char *unity_class_name(uint64_t obj);
const char *unity_text(uint64_t string, char *out, size_t cap); // a System.String's text (ASCII)
uint64_t unity_string(Cpu *c, const char *text);                // a System.String of UTF-8 text (Basic Multilingual Plane)
uint64_t unity_type(Cpu *c, uint64_t klass);                    // System.Type of an Il2CppClass
uint64_t unity_type_named(Cpu *c, uint64_t instance, const char *name);   // ... of the one named so among instance's class and its bases; 0 if none
uint64_t unity_type_by_name(Cpu *c, const char *name);           // ... of an engine or System class ("UnityEngine.Mesh"), 0 when stripped
uint64_t unity_blank(Cpu *c, const char *name);                  // an object of such a class before its constructor
void unity_keep_asset(Cpu *c, uint64_t obj);                     // ... kept for good, by the game's clean-ups too
uint64_t unity_native(uint64_t obj);                            // what an *_Injected method takes for obj
// Up to four floats an *_Injected method writes (get) or reads (set).
void unity_get(Cpu *c, uint64_t off, uint64_t obj, float v[4]);
void unity_set(Cpu *c, uint64_t off, uint64_t obj, const float v[4]);
uint64_t unity_transform(Cpu *c, uint64_t component);
uint64_t unity_find(Cpu *c, uint64_t component, const char *path);
uint64_t unity_object(Cpu *c, uint64_t component);               // its GameObject
int unity_children(Cpu *c, uint64_t transform);
uint64_t unity_child(Cpu *c, uint64_t transform, int i);
uint64_t unity_component(Cpu *c, uint64_t component, uint64_t type);
int unity_layer(Cpu *c, uint64_t component);
void unity_set_layer(Cpu *c, uint64_t component, int layer);
void unity_set_active(Cpu *c, uint64_t component, int on);
uint64_t unity_array(Cpu *c, uint64_t type, uint32_t n);         // a new array of n elements, 0 when it fails
void unity_keep(Cpu *c, uint64_t obj);                          // never collected: the collector does not see host memory
void unity_store(uint64_t addr, uint64_t value);                // a pointer field, with the collector's write barrier
// Own text on a LocalizationTarget; neither its Start nor a language change puts the game's text back.
void unity_set_label(Cpu *c, uint64_t target, const char *text);

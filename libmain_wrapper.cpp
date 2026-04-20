/*
 * TOTF2 Mod v1.0 - In-Game VR Slider Controls
 *
 * Creates UI Sliders on the tablet that respond to stylus/pointer input.
 * No controller buttons needed - just drag the sliders with the pen.
 *
 * Config: /sdcard/Android/data/com.HalfbrickStudios.TheThrilloftheFight2/files/totf2_config.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <unistd.h>
#include <android/log.h>
#include <pthread.h>
#include <jni.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <errno.h>

#define LOG_TAG "TOTF2Mod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

#define CONFIG_PATH "/sdcard/Android/data/com.HalfbrickStudios.TheThrilloftheFight2/files/totf2_config.txt"

struct Il2CppArray {
    void* klass; void* monitor; void* bounds; size_t max_length; void* items[0];
};

// IL2CPP API
typedef void* (*fn_domain_get)();
typedef void** (*fn_domain_get_assemblies)(void*, size_t*);
typedef void* (*fn_assembly_get_image)(void*);
typedef void* (*fn_class_from_name)(void*, const char*, const char*);
typedef void* (*fn_class_get_field_from_name)(void*, const char*);
typedef void (*fn_field_get_value)(void*, void*, void*);
typedef void (*fn_field_set_value)(void*, void*, void*);
typedef void* (*fn_class_get_fields)(void*, void**);
typedef const char* (*fn_field_get_name)(void*);
typedef void* (*fn_object_get_class)(void*);
typedef const char* (*fn_class_get_name)(void*);
typedef void* (*fn_class_get_method_from_name)(void*, const char*, int);
typedef void* (*fn_runtime_invoke)(void*, void*, void**, void**);
typedef size_t (*fn_field_get_offset)(void*);
typedef void* (*fn_class_get_parent)(void*);
typedef void* (*fn_class_get_methods)(void*, void**);
typedef const char* (*fn_method_get_name)(void*);
typedef int (*fn_method_get_param_count)(void*);
typedef void* (*fn_string_new)(const char*);
typedef void* (*fn_object_new)(void*);
typedef void* (*fn_class_get_type)(void*);
typedef void* (*fn_type_get_object)(void*);

static fn_domain_get il2cpp_domain_get;
static fn_domain_get_assemblies il2cpp_domain_get_assemblies;
static fn_assembly_get_image il2cpp_assembly_get_image;
static fn_class_from_name il2cpp_class_from_name;
static fn_class_get_field_from_name il2cpp_class_get_field_from_name;
static fn_field_get_value il2cpp_field_get_value;
static fn_field_set_value il2cpp_field_set_value;
static fn_class_get_fields il2cpp_class_get_fields;
static fn_field_get_name il2cpp_field_get_name;
static fn_object_get_class il2cpp_object_get_class;
static fn_class_get_name il2cpp_class_get_name;
static fn_class_get_method_from_name il2cpp_class_get_method_from_name;
static fn_runtime_invoke il2cpp_runtime_invoke;
static fn_field_get_offset il2cpp_field_get_offset;
static fn_class_get_parent il2cpp_class_get_parent;
static fn_class_get_methods il2cpp_class_get_methods;
static fn_method_get_name il2cpp_method_get_name;
static fn_method_get_param_count il2cpp_method_get_param_count;
static fn_string_new il2cpp_string_new;
static fn_object_new il2cpp_object_new;
static fn_class_get_type il2cpp_class_get_type;
static fn_type_get_object il2cpp_type_get_object;

// ============ Settings ============

#define NUM_ARCH_FIELDS 13  // ArchetypeConfig fields
#define NUM_STUN_FIELDS 2   // StunConfig fields
#define NUM_AIDC_FIELDS 1   // AIDifficultyConfig direct fields
#define NUM_GLOBAL_FIELDS 1 // Global fields (TimeScale)
#define NUM_SLIDERS (NUM_ARCH_FIELDS + NUM_STUN_FIELDS + NUM_AIDC_FIELDS + NUM_GLOBAL_FIELDS)
#define NUM_PRESETS 14

struct SliderDef {
    const char* field;
    const char* label;
    float min_val, max_val, step, value;
    void* value_text;
    int config_type; // 0=archetype, 1=stunconfig, 2=aidc
};

static SliderDef g_sliders[NUM_SLIDERS] = {
    // ArchetypeConfig fields (0-12)
    {"m_aggressiveness",              "Aggro",      0.0f,  1.0f,  0.05f, 0.3f,  NULL, 0},
    {"m_attackCooldown",              "Atk CD",     0.5f,  10.0f, 0.25f, 4.0f,  NULL, 0},
    {"m_attackSpeedMultiplierBound2", "Punch Spd",  0.1f,  2.0f,  0.05f, 0.7f,  NULL, 0},
    {"m_counterPunchChance",          "Counter",    0.0f,  1.5f,  0.05f, 0.3f,  NULL, 0},
    {"m_dodgeDelayMax",               "Dodge Dly",  0.0f,  10.0f, 0.25f, 1.5f,  NULL, 0},
    {"m_guardHoldTimeLimit",          "Guard",      0.01f, 5.0f,  0.05f, 0.05f, NULL, 0},
    {"m_defendCooldown",              "Def CD",     0.1f,  3.0f,  0.05f, 0.8f,  NULL, 0},
    {"m_rollSpeedMultiplier",         "Roll Spd",   0.1f,  2.0f,  0.05f, 1.0f,  NULL, 0},
    {"m_leanBackSpeedMultiplier",     "Lean Spd",   0.1f,  2.0f,  0.05f, 1.0f,  NULL, 0},
    {"m_headWeakpointHurtDuration",   "Head Stn",   0.1f,  5.0f,  0.1f,  0.25f, NULL, 0},
    {"m_bodyWeakpointHurtDuration",   "Body Stn",   0.1f,  5.0f,  0.1f,  1.0f,  NULL, 0},
    {"m_hurtWeightIncreaseRate",      "Dmg Rate",   0.1f,  10.0f, 0.25f, 1.0f,  NULL, 0},
    {"m_hurtWeightDecreaseRate",      "Recovery",   0.1f,  10.0f, 0.25f, 2.5f,  NULL, 0},
    // StunConfig fields (13-14) - per difficulty tier
    {"m_damageCapacity",              "KO Thresh",  5.0f,  200.0f,5.0f,  60.0f, NULL, 1},
    {"<StunDuration>k__BackingField", "Stun Dur",   0.1f,  10.0f, 0.25f, 2.0f,  NULL, 1},
    // AIDifficultyConfig direct fields (15)
    {"<ImpulseMultiplier>k__BackingField","Punch Force",0.1f,5.0f,0.1f, 1.0f, NULL, 2},
    // Global fields (16)
    {"timeScale",                         "Time Scale", 0.1f, 2.0f, 0.1f, 1.0f, NULL, 3},
};

struct Preset {
    const char* name;
    float values[NUM_SLIDERS];
};

// Aggro,AtkCD,PunchSpd,Counter,DodgeDly,Guard,DefCD,RollSpd,LeanSpd,HeadStn,BodyStn,DmgRate,Recovery,KOThresh,StunDur,PunchForce,TimeScale
static Preset g_presets[NUM_PRESETS] = {
    {"Punching Bag", {0.05f,10.0f,0.2f, 0.0f, 10.0f,0.01f,0.1f, 0.1f, 0.1f, 3.0f, 5.0f, 5.0f, 0.1f, 10.0f, 5.0f, 0.5f, 1.0f}},
    {"Easy",         {0.3f, 3.5f, 0.95f,0.3f, 1.5f, 0.1f, 1.0f, 1.0f, 1.0f, 0.5f, 2.0f, 1.0f, 2.5f, 40.0f, 3.0f, 0.8f, 1.0f}},
    {"Medium",       {0.5f, 2.0f, 1.1f, 0.5f, 0.75f,0.2f, 1.15f,1.35f,1.3f, 0.25f,1.0f, 1.0f, 2.5f, 60.0f, 2.0f, 1.0f, 1.0f}},
    {"Hard",         {0.7f, 1.0f, 1.4f, 1.0f, 0.1f, 0.5f, 1.5f, 1.5f, 1.5f, 0.1f, 0.5f, 0.5f, 5.0f, 100.f, 1.0f, 1.5f, 1.0f}},
    {"One Punch",    {0.5f, 2.0f, 1.0f, 0.3f, 0.75f,0.1f, 1.0f, 1.0f, 1.0f, 5.0f, 5.0f, 10.0f,0.1f, 5.0f,  8.0f, 0.5f, 1.0f}},
    {"Drunk",        {0.4f, 5.0f, 0.5f, 0.1f, 5.0f, 0.02f,0.3f, 0.3f, 0.3f, 1.0f, 2.0f, 2.0f, 1.0f, 30.0f, 4.0f, 0.5f, 0.5f}},
    {"Slippery",     {0.3f, 3.0f, 0.6f, 0.8f, 0.1f, 0.05f,2.0f, 2.0f, 2.0f, 0.1f, 0.3f, 0.3f, 5.0f, 80.0f, 1.0f, 0.8f, 1.0f}},
    {"Boss Fight",   {0.9f, 0.6f, 1.8f, 1.5f, 0.05f,1.5f, 2.0f, 2.0f, 2.0f, 0.1f, 0.1f, 0.1f, 10.0f,200.f, 0.5f, 2.0f, 1.0f}},
    {"Slow Mo",      {0.5f, 2.0f, 1.0f, 0.5f, 0.75f,0.2f, 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 2.5f, 60.0f, 3.0f, 1.0f, 0.3f}},
    {"Brawler",      {1.0f, 0.5f, 1.5f, 0.0f, 10.0f,0.0f, 0.1f, 0.1f, 0.1f, 0.5f, 1.0f, 2.0f, 1.0f, 40.0f, 2.0f, 2.0f, 1.0f}},
    {"Counter Pro",  {0.2f, 4.0f, 0.8f, 1.5f, 0.05f,0.8f, 2.0f, 2.0f, 2.0f, 0.1f, 0.3f, 0.5f, 5.0f, 80.0f, 1.0f, 1.0f, 1.0f}},
    {"Glass Cannon", {0.8f, 0.8f, 1.8f, 0.5f, 0.3f, 0.1f, 0.5f, 0.5f, 0.5f, 3.0f, 3.0f, 8.0f, 0.1f, 8.0f,  6.0f, 2.0f, 1.0f}},
    {"Superhuman",   {1.0f, 0.5f, 2.0f, 1.5f, 0.05f,2.0f, 2.0f, 2.0f, 2.0f, 0.1f, 0.1f, 0.1f, 10.0f,200.f, 0.5f, 3.0f, 1.0f}},
    {"Bullet Time",  {0.7f, 1.0f, 1.4f, 1.0f, 0.1f, 0.5f, 1.5f, 1.5f, 1.5f, 0.5f, 1.0f, 1.0f, 2.5f, 60.0f, 2.0f, 1.5f, 0.4f}},
};

// Preset button components
static void* g_preset_btns[NUM_PRESETS] = {};

static JavaVM* g_jvm = NULL;

// AI configs - per difficulty tier
static void* g_archetypes[8] = {};   // ArchetypeConfig objects
static void* g_stunconfigs[8] = {};   // StunConfig objects
static void* g_aidcs[8] = {};         // AIDifficultyConfig objects (for ImpulseMultiplier)
static int g_archetype_count = 0;

// Hook state
typedef void (*OriginalMethodFn)(void* thisPtr);
static OriginalMethodFn g_original_method = NULL;
static volatile bool g_ui_created = false;

// Cached classes/methods for UI creation
static void* cls_GameObject = NULL;
static void* cls_Slider = NULL;
static void* cls_Image = NULL;
static void* cls_TMP = NULL;
static void* cls_RectTransform = NULL;
static void* method_AddComponent = NULL;
static void* method_go_ctor = NULL;
static void* method_get_transform = NULL;

// ============ Config File ============

static void write_config_file() {
    FILE* f = fopen(CONFIG_PATH, "w");
    if (!f) return;
    fprintf(f, "# TOTF2 AI Config\n");
    for (int i = 0; i < NUM_SLIDERS; i++)
        fprintf(f, "%s=%.4f\n", g_sliders[i].field, g_sliders[i].value);
    fclose(f);
}

static void load_config_file() {
    FILE* f = fopen(CONFIG_PATH, "r");
    if (!f) { write_config_file(); return; }
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char* field = line;
        while (*field == ' ') field++;
        char* end = field + strlen(field) - 1;
        while (end > field && (*end == ' ' || *end == '\n' || *end == '\r')) *end-- = '\0';
        float val = (float)atof(eq + 1);
        for (int i = 0; i < NUM_SLIDERS; i++)
            if (strcmp(g_sliders[i].field, field) == 0) { g_sliders[i].value = val; break; }
    }
    fclose(f);
}

// ============ IL2CPP Helpers ============

static bool load_il2cpp() {
    void* h = dlopen("libil2cpp.so", RTLD_NOLOAD);
    if (!h) return false;
    #define L(name) il2cpp_##name = (fn_##name)dlsym(h, "il2cpp_" #name)
    L(domain_get); L(domain_get_assemblies); L(assembly_get_image);
    L(class_from_name); L(class_get_field_from_name);
    L(field_get_value); L(field_set_value); L(class_get_fields);
    L(field_get_name); L(object_get_class); L(class_get_name);
    L(class_get_method_from_name); L(runtime_invoke);
    L(field_get_offset); L(class_get_parent);
    L(class_get_methods); L(method_get_name); L(method_get_param_count);
    L(string_new); L(object_new);
    L(class_get_type); L(type_get_object);
    #undef L
    return il2cpp_domain_get != NULL;
}

static void* find_class(const char* ns, const char* name) {
    void* domain = il2cpp_domain_get();
    size_t count = 0;
    void** asms = il2cpp_domain_get_assemblies(domain, &count);
    for (size_t i = 0; i < count; i++) {
        void* img = il2cpp_assembly_get_image(asms[i]);
        if (!img) continue;
        void* cls = il2cpp_class_from_name(img, ns, name);
        if (cls) return cls;
    }
    return NULL;
}

static void* invoke(void* method, void* obj, void** args) {
    void* exc = NULL;
    void* ret = il2cpp_runtime_invoke(method, obj, args, &exc);
    return exc ? NULL : ret;
}

static void* get_type_object(void* klass) {
    return il2cpp_type_get_object(il2cpp_class_get_type(klass));
}

static void* create_go(const char* name) {
    void* go = il2cpp_object_new(cls_GameObject);
    void* str = il2cpp_string_new(name);
    void* args[] = { str };
    void* exc = NULL;
    il2cpp_runtime_invoke(method_go_ctor, go, args, &exc);
    return exc ? NULL : go;
}

static void* add_component(void* go, void* klass) {
    void* type = get_type_object(klass);
    void* args[] = { type };
    return invoke(method_AddComponent, go, args);
}

static void* get_transform(void* go) {
    return invoke(method_get_transform, go, NULL);
}

static void set_parent(void* child_tf, void* parent_tf) {
    void* cls = il2cpp_object_get_class(child_tf);
    void* m = il2cpp_class_get_method_from_name(cls, "SetParent", 2);
    if (m) {
        bool stays = false;
        void* args[] = { parent_tf, &stays };
        void* exc = NULL;
        il2cpp_runtime_invoke(m, child_tf, args, &exc);
    }
}

static void set_local_pos(void* tf, float x, float y, float z) {
    void* cls = il2cpp_object_get_class(tf);
    void* m = il2cpp_class_get_method_from_name(cls, "set_localPosition_Injected", 1);
    if (m) {
        struct { float x, y, z; } pos = {x, y, z};
        typedef void (*Fn)(void*, void*);
        (*(Fn*)m)(tf, &pos);
    }
}

static void set_size_delta(void* tf, float w, float h) {
    void* m = il2cpp_class_get_method_from_name(cls_RectTransform, "set_sizeDelta_Injected", 1);
    if (m) {
        struct { float x, y; } sz = {w, h};
        typedef void (*Fn)(void*, void*);
        (*(Fn*)m)(tf, &sz);
    }
}

static void set_anchor_min(void* tf, float x, float y) {
    void* m = il2cpp_class_get_method_from_name(cls_RectTransform, "set_anchorMin_Injected", 1);
    if (m) {
        struct { float x, y; } v = {x, y};
        typedef void (*Fn)(void*, void*);
        (*(Fn*)m)(tf, &v);
    }
}

static void set_anchor_max(void* tf, float x, float y) {
    void* m = il2cpp_class_get_method_from_name(cls_RectTransform, "set_anchorMax_Injected", 1);
    if (m) {
        struct { float x, y; } v = {x, y};
        typedef void (*Fn)(void*, void*);
        (*(Fn*)m)(tf, &v);
    }
}

static void set_pivot(void* tf, float x, float y) {
    void* m = il2cpp_class_get_method_from_name(cls_RectTransform, "set_pivot_Injected", 1);
    if (m) {
        struct { float x, y; } v = {x, y};
        typedef void (*Fn)(void*, void*);
        (*(Fn*)m)(tf, &v);
    }
}

// ============ AI Patching ============

static void apply_settings() {
    for (int a = 0; a < g_archetype_count; a++) {
        // Patch ArchetypeConfig fields
        if (g_archetypes[a]) {
            void* klass = il2cpp_object_get_class(g_archetypes[a]);
            for (int i = 0; i < NUM_SLIDERS; i++) {
                if (g_sliders[i].config_type != 0) continue;
                void* field = il2cpp_class_get_field_from_name(klass, g_sliders[i].field);
                if (field) il2cpp_field_set_value(g_archetypes[a], field, &g_sliders[i].value);
            }
        }
        // Patch StunConfig fields
        if (g_stunconfigs[a]) {
            void* klass = il2cpp_object_get_class(g_stunconfigs[a]);
            for (int i = 0; i < NUM_SLIDERS; i++) {
                if (g_sliders[i].config_type != 1) continue;
                void* field = il2cpp_class_get_field_from_name(klass, g_sliders[i].field);
                if (field) il2cpp_field_set_value(g_stunconfigs[a], field, &g_sliders[i].value);
            }
        }
        // Patch AIDifficultyConfig direct fields (ImpulseMultiplier)
        if (g_aidcs[a]) {
            void* klass = il2cpp_object_get_class(g_aidcs[a]);
            for (int i = 0; i < NUM_SLIDERS; i++) {
                if (g_sliders[i].config_type != 2) continue;
                void* field = il2cpp_class_get_field_from_name(klass, g_sliders[i].field);
                if (field) il2cpp_field_set_value(g_aidcs[a], field, &g_sliders[i].value);
            }
        }
    }

    // Apply global settings (Time.timeScale)
    for (int i = 0; i < NUM_SLIDERS; i++) {
        if (g_sliders[i].config_type != 3) continue;
        if (strcmp(g_sliders[i].field, "timeScale") == 0) {
            static void* time_cls = NULL;
            static void* set_ts = NULL;
            if (!time_cls) {
                time_cls = find_class("UnityEngine", "Time");
                if (time_cls) set_ts = il2cpp_class_get_method_from_name(time_cls, "set_timeScale", 1);
            }
            if (set_ts) {
                void* args[] = { &g_sliders[i].value };
                void* exc = NULL;
                il2cpp_runtime_invoke(set_ts, NULL, args, &exc);
            }
        }
    }
}

static bool fetch_archetypes() {
    g_archetype_count = 0;
    void* gm_cls = find_class("TOTF2.Systems", "GameManager");
    if (!gm_cls) return false;
    void* get_inst = il2cpp_class_get_method_from_name(gm_cls, "get_Instance", 0);
    if (!get_inst) return false;
    void* gm = invoke(get_inst, NULL, NULL);
    if (!gm) return false;
    void* get_gc = il2cpp_class_get_method_from_name(gm_cls, "get_GameConfig", 0);
    void* gc = invoke(get_gc, gm, NULL);
    if (!gc) return false;
    void* gc_cls = il2cpp_object_get_class(gc);
    void* get_ai = il2cpp_class_get_method_from_name(gc_cls, "get_AIDifficultyConfigs", 0);
    if (!get_ai) return false;
    void* configs = invoke(get_ai, gc, NULL);
    if (!configs) return false;
    Il2CppArray* arr = (Il2CppArray*)configs;
    void* aidc_cls = find_class("TOTF2.AI", "AIDifficultyConfig");
    if (!aidc_cls) return false;
    void* af = il2cpp_class_get_field_from_name(aidc_cls, "<Archetype>k__BackingField");
    void* sf = il2cpp_class_get_field_from_name(aidc_cls, "<StunConfig>k__BackingField");
    for (size_t i = 0; i < arr->max_length && g_archetype_count < 8; i++) {
        if (!arr->items[i]) continue;
        void* arch = NULL;
        void* stun = NULL;
        if (af) il2cpp_field_get_value(arr->items[i], af, &arch);
        if (sf) il2cpp_field_get_value(arr->items[i], sf, &stun);
        if (arch) {
            g_archetypes[g_archetype_count] = arch;
            g_stunconfigs[g_archetype_count] = stun;
            g_aidcs[g_archetype_count] = arr->items[i];
            g_archetype_count++;
        }
    }
    LOGI("Fetched %d configs (stun=%p aidc=%p)", g_archetype_count,
         g_archetype_count > 0 ? g_stunconfigs[0] : NULL,
         g_archetype_count > 0 ? g_aidcs[0] : NULL);
    return g_archetype_count > 0;
}

// Button component pointers for press detection
static void* g_minus_btns[NUM_SLIDERS] = {};
static void* g_plus_btns[NUM_SLIDERS] = {};

// ============ UI Creation (runs on main thread) ============

static void* find_mainmenu_transform() {
    void* obj_cls = find_class("UnityEngine", "Object");
    void* canvas_cls = find_class("UnityEngine", "Canvas");
    void* comp_cls = find_class("UnityEngine", "Component");
    void* get_go_m = il2cpp_class_get_method_from_name(comp_cls, "get_gameObject", 0);
    void* get_name_m = il2cpp_class_get_method_from_name(cls_GameObject, "get_name", 0);

    void* find_all = NULL;
    void* iter = NULL; void* m;
    while ((m = il2cpp_class_get_methods(obj_cls, &iter))) {
        if (strcmp(il2cpp_method_get_name(m), "FindObjectsOfType") == 0 &&
            il2cpp_method_get_param_count(m) == 1) { find_all = m; break; }
    }
    if (!find_all) return NULL;

    void* canvas_type = get_type_object(canvas_cls);
    void* fa[] = { canvas_type };
    void* exc = NULL;
    void* arr_obj = il2cpp_runtime_invoke(find_all, NULL, fa, &exc);
    if (!arr_obj || exc) return NULL;

    Il2CppArray* arr = (Il2CppArray*)arr_obj;
    for (size_t i = 0; i < arr->max_length; i++) {
        void* c = arr->items[i];
        if (!c) continue;
        void* c_go = invoke(get_go_m, c, NULL);
        if (!c_go) continue;
        void* name_obj = invoke(get_name_m, c_go, NULL);
        if (!name_obj) continue;
        int slen = *(int*)((char*)name_obj + 0x10);
        char buf[64] = {};
        uint16_t* chars = (uint16_t*)((char*)name_obj + 0x14);
        for (int j = 0; j < slen && j < 63; j++) buf[j] = (char)chars[j];
        if (strcmp(buf, "MainMenu") == 0)
            return get_transform(c_go);
    }
    return NULL;
}

static void* create_slider_row(void* parent_tf, int index, SliderDef* def) {
    void* exc = NULL;
    char name[64];

    // Row container
    snprintf(name, sizeof(name), "TOTF2_Row%d", index);
    void* row_go = create_go(name);
    if (!row_go) return NULL;
    void* row_tf = get_transform(row_go);
    set_parent(row_tf, parent_tf);
    float ypos = -30.0f * index;
    set_local_pos(row_tf, 0, ypos, 0);
    set_size_delta(row_tf, 280, 25);

    // Label text
    snprintf(name, sizeof(name), "TOTF2_Label%d", index);
    void* label_go = create_go(name);
    void* label_tf = get_transform(label_go);
    set_parent(label_tf, row_tf);
    set_local_pos(label_tf, -100, 0, 0);
    set_size_delta(label_tf, 100, 25);

    if (cls_TMP) {
        void* label_tmp = add_component(label_go, cls_TMP);
        if (label_tmp) {
            void* tc = il2cpp_object_get_class(label_tmp);
            void* set_text = il2cpp_class_get_method_from_name(tc, "set_text", 1);
            void* set_fs = il2cpp_class_get_method_from_name(tc, "set_fontSize", 1);
            if (set_text) {
                void* str = il2cpp_string_new(def->label);
                void* a[] = { str };
                il2cpp_runtime_invoke(set_text, label_tmp, a, &exc);
            }
            if (set_fs) {
                float fs = 16.0f;
                void* a[] = { &fs };
                il2cpp_runtime_invoke(set_fs, label_tmp, a, &exc);
            }
        }
    }

    // Slider background
    snprintf(name, sizeof(name), "TOTF2_Slider%d", index);
    void* slider_go = create_go(name);
    void* slider_tf = get_transform(slider_go);
    set_parent(slider_tf, row_tf);
    set_local_pos(slider_tf, 50, 0, 0);
    set_size_delta(slider_tf, 140, 20);

    // Add Image for background
    if (cls_Image) add_component(slider_go, cls_Image);

    // Handle area
    void* handle_area_go = create_go("HandleArea");
    void* handle_area_tf = get_transform(handle_area_go);
    set_parent(handle_area_tf, slider_tf);
    set_local_pos(handle_area_tf, 0, 0, 0);
    set_size_delta(handle_area_tf, 140, 20);
    set_anchor_min(handle_area_tf, 0, 0);
    set_anchor_max(handle_area_tf, 1, 1);

    // Handle
    void* handle_go = create_go("Handle");
    void* handle_tf = get_transform(handle_go);
    set_parent(handle_tf, handle_area_tf);
    set_size_delta(handle_tf, 15, 20);
    void* handle_img = NULL;
    if (cls_Image) handle_img = add_component(handle_go, cls_Image);

    // Add Slider component
    void* slider = add_component(slider_go, cls_Slider);
    if (!slider) { LOGE("Failed to add Slider component for %s", def->label); return NULL; }

    // Set m_HandleRect field directly
    void* slider_cls = il2cpp_object_get_class(slider);
    void* f_handleRect = il2cpp_class_get_field_from_name(slider_cls, "m_HandleRect");
    if (f_handleRect) {
        il2cpp_field_set_value(slider, f_handleRect, &handle_tf);
        LOGI("Set m_HandleRect for %s", def->label);
    }

    // Set min/max/value via methods
    void* set_min = il2cpp_class_get_method_from_name(slider_cls, "set_minValue", 1);
    void* set_max = il2cpp_class_get_method_from_name(slider_cls, "set_maxValue", 1);
    void* set_val = il2cpp_class_get_method_from_name(slider_cls, "set_value", 1);

    if (set_min) { void* a[] = { &def->min_val }; il2cpp_runtime_invoke(set_min, slider, a, &exc); }
    if (set_max) { void* a[] = { &def->max_val }; il2cpp_runtime_invoke(set_max, slider, a, &exc); }
    if (set_val) { void* a[] = { &def->value };    il2cpp_runtime_invoke(set_val, slider, a, &exc); }

    // def->slider_obj removed

    // Value display text
    snprintf(name, sizeof(name), "TOTF2_Val%d", index);
    void* val_go = create_go(name);
    void* val_tf = get_transform(val_go);
    set_parent(val_tf, row_tf);
    set_local_pos(val_tf, 140, 0, 0);
    set_size_delta(val_tf, 45, 25);

    if (cls_TMP) {
        void* val_tmp = add_component(val_go, cls_TMP);
        if (val_tmp) {
            def->value_text = val_tmp;
            void* tc = il2cpp_object_get_class(val_tmp);
            void* set_fs = il2cpp_class_get_method_from_name(tc, "set_fontSize", 1);
            if (set_fs) { float fs = 14.0f; void* a[] = { &fs }; il2cpp_runtime_invoke(set_fs, val_tmp, a, &exc); }
            // Set initial value text
            char vbuf[16]; snprintf(vbuf, sizeof(vbuf), "%.2f", def->value);
            void* set_text = il2cpp_class_get_method_from_name(tc, "set_text", 1);
            if (set_text) { void* s = il2cpp_string_new(vbuf); void* a[] = { s }; il2cpp_runtime_invoke(set_text, val_tmp, a, &exc); }
        }
    }

    LOGI("Created slider: %s (%.2f - %.2f = %.2f)", def->label, def->min_val, def->max_val, def->value);
    return slider_go;
}

static void create_ui() {
    LOGI("Creating text UI on tablet...");

    // Resolve classes
    cls_GameObject = find_class("UnityEngine", "GameObject");
    cls_TMP = find_class("TMPro", "TextMeshProUGUI");
    cls_RectTransform = find_class("UnityEngine", "RectTransform");

    if (!cls_GameObject) {
        LOGE("GameObject class not found");
        return;
    }
    LOGI("Classes: GO=%p TMP=%p RT=%p", cls_GameObject, cls_TMP, cls_RectTransform);

    // Resolve common methods
    method_go_ctor = il2cpp_class_get_method_from_name(cls_GameObject, ".ctor", 1);
    method_get_transform = il2cpp_class_get_method_from_name(cls_GameObject, "get_transform", 0);

    void* iter = NULL; void* m;
    while ((m = il2cpp_class_get_methods(cls_GameObject, &iter))) {
        if (strcmp(il2cpp_method_get_name(m), "AddComponent") == 0 &&
            il2cpp_method_get_param_count(m) == 1) { method_AddComponent = m; break; }
    }

    if (!method_go_ctor || !method_get_transform || !method_AddComponent) {
        LOGE("Missing methods"); return;
    }

    // Find MainMenu canvas
    void* parent_tf = find_mainmenu_transform();
    if (!parent_tf) { LOGE("MainMenu canvas not found"); return; }
    LOGI("Found MainMenu canvas");

    // Create ONE GameObject, parent to MainMenu, add TMP to it
    // Create ONE text GO with TMP, then clone it for each row
    LOGI("Creating template text GO...");
    void* template_go = create_go("TOTF2_Template");
    if (!template_go) { LOGE("Template GO failed"); return; }
    void* template_tf = get_transform(template_go);
    set_parent(template_tf, parent_tf);
    set_local_pos(template_tf, -40, 260, 0);

    void* template_tmp = NULL;
    if (cls_TMP) {
        template_tmp = add_component(template_go, cls_TMP);
        if (template_tmp) {
            void* tc = il2cpp_object_get_class(template_tmp);
            void* exc = NULL;
            void* set_fs = il2cpp_class_get_method_from_name(tc, "set_fontSize", 1);
            if (set_fs) { float fs = 24.0f; void* a[] = { &fs }; il2cpp_runtime_invoke(set_fs, template_tmp, a, &exc); }
            // Set title text
            void* set_text = il2cpp_class_get_method_from_name(tc, "set_text", 1);
            if (set_text) {
                void* s = il2cpp_string_new("<b>AI DIFFICULTY MOD</b>");
                void* a[] = { s };
                il2cpp_runtime_invoke(set_text, template_tmp, a, &exc);
            }
            LOGI("Template TMP added");
        }
    }
    if (!template_tmp) { LOGE("TMP failed"); return; }

    // Find Object.Instantiate and GetComponent
    void* obj_cls = find_class("UnityEngine", "Object");
    void* instantiate = NULL;
    {
        void* iter2 = NULL; void* m2;
        while ((m2 = il2cpp_class_get_methods(obj_cls, &iter2))) {
            if (strcmp(il2cpp_method_get_name(m2), "Instantiate") == 0 &&
                il2cpp_method_get_param_count(m2) == 1) { instantiate = m2; break; }
        }
    }
    if (!instantiate) { LOGE("Instantiate not found"); return; }

    void* tmp_type = get_type_object(cls_TMP);
    void* getcomp = NULL;
    {
        void* iter3 = NULL; void* m3;
        while ((m3 = il2cpp_class_get_methods(cls_GameObject, &iter3))) {
            if (strcmp(il2cpp_method_get_name(m3), "GetComponent") == 0 &&
                il2cpp_method_get_param_count(m3) == 1) { getcomp = m3; break; }
        }
    }

    // Find existing MenuButton in scene to clone for +/- buttons
    void* menubutton_cls = find_class("TOTF2.UI.Elements", "MenuButton");
    void* button_cls = find_class("UnityEngine.UI", "Button");
    void* comp_cls = find_class("UnityEngine", "Component");
    void* get_go_m = il2cpp_class_get_method_from_name(comp_cls, "get_gameObject", 0);
    void* find_all = NULL;
    {
        void* iter4 = NULL; void* m4;
        while ((m4 = il2cpp_class_get_methods(obj_cls, &iter4))) {
            if (strcmp(il2cpp_method_get_name(m4), "FindObjectsOfType") == 0 &&
                il2cpp_method_get_param_count(m4) == 1) { find_all = m4; break; }
        }
    }

    // Find the FIRST button - same one used for +/- which works fine
    void* source_button_go = NULL;
    if (find_all && button_cls) {
        void* btn_type = get_type_object(button_cls);
        void* fa2[] = { btn_type };
        void* exc2 = NULL;
        void* btns = il2cpp_runtime_invoke(find_all, NULL, fa2, &exc2);
        if (btns && !exc2) {
            Il2CppArray* btn_arr = (Il2CppArray*)btns;
            LOGI("Found %zu buttons", btn_arr->max_length);
            if (btn_arr->max_length > 0 && btn_arr->items[0]) {
                source_button_go = invoke(get_go_m, btn_arr->items[0], NULL);
            }
        }
    }

    void* exc = NULL;

    // For each setting: create label (cloned text) + two buttons (cloned buttons)
    for (int i = 0; i < NUM_SLIDERS; i++) {
        float ypos = 235.0f - (32.0f * i);

        // Clone template text for label+value
        void* text_args[] = { template_go };
        void* text_clone = il2cpp_runtime_invoke(instantiate, NULL, text_args, &exc);
        if (!text_clone || exc) continue;
        void* text_clone_tf = get_transform(text_clone);
        set_parent(text_clone_tf, parent_tf);
        set_local_pos(text_clone_tf, 20, ypos, 0);

        // Get TMP and set text
        void* clone_tmp = NULL;
        if (getcomp) {
            void* gc[] = { tmp_type };
            clone_tmp = il2cpp_runtime_invoke(getcomp, text_clone, gc, &exc);
        }
        if (clone_tmp) {
            char buf[64];
            snprintf(buf, sizeof(buf), "%-12s %5.2f", g_sliders[i].label, g_sliders[i].value);
            void* tc = il2cpp_object_get_class(clone_tmp);
            void* st = il2cpp_class_get_method_from_name(tc, "set_text", 1);
            if (st) { void* s = il2cpp_string_new(buf); void* a[] = { s }; il2cpp_runtime_invoke(st, clone_tmp, a, &exc); }
        }
        g_sliders[i].value_text = clone_tmp;

        // Clone [-] button
        if (source_button_go) {
            void* minus_args[] = { source_button_go };
            void* minus_clone = il2cpp_runtime_invoke(instantiate, NULL, minus_args, &exc);
            if (minus_clone && !exc) {
                void* minus_tf = get_transform(minus_clone);
                set_parent(minus_tf, parent_tf);
                set_local_pos(minus_tf, 170, ypos, 0);
                set_size_delta(minus_tf, 30, 30);

                // Find TMP in button children and set text to "-"
                // GetComponentInChildren(Type)
                void* gcic = il2cpp_class_get_method_from_name(cls_GameObject, "GetComponentInChildren", 1);
                if (gcic) {
                    void* gc[] = { tmp_type };
                    void* btn_tmp = il2cpp_runtime_invoke(gcic, minus_clone, gc, &exc);
                    if (btn_tmp) {
                        void* tc = il2cpp_object_get_class(btn_tmp);
                        void* st = il2cpp_class_get_method_from_name(tc, "set_text", 1);
                        if (st) { void* s = il2cpp_string_new("-"); void* a[] = { s }; il2cpp_runtime_invoke(st, btn_tmp, a, &exc); }
                    }
                }

                // Clear onClick events from clone
                void* btn_comp = NULL;
                if (getcomp) {
                    void* btn_type2 = get_type_object(button_cls);
                    void* gc[] = { btn_type2 };
                    btn_comp = il2cpp_runtime_invoke(getcomp, minus_clone, gc, &exc);
                }
                if (btn_comp) {
                    void* bc = il2cpp_object_get_class(btn_comp);
                    void* f_onclick = il2cpp_class_get_field_from_name(bc, "m_OnClick");
                    if (f_onclick) { void* null_ptr = NULL; il2cpp_field_set_value(btn_comp, f_onclick, &null_ptr); }
                }

                g_minus_btns[i] = btn_comp;
                LOGI("  [-] button cloned for %s", g_sliders[i].label);
            }
        }

        // Clone [+] button
        if (source_button_go) {
            void* plus_args[] = { source_button_go };
            void* plus_clone = il2cpp_runtime_invoke(instantiate, NULL, plus_args, &exc);
            if (plus_clone && !exc) {
                void* plus_tf = get_transform(plus_clone);
                set_parent(plus_tf, parent_tf);
                set_local_pos(plus_tf, 205, ypos, 0);
                set_size_delta(plus_tf, 30, 30);

                void* gcic = il2cpp_class_get_method_from_name(cls_GameObject, "GetComponentInChildren", 1);
                if (gcic) {
                    void* gc[] = { tmp_type };
                    void* btn_tmp = il2cpp_runtime_invoke(gcic, plus_clone, gc, &exc);
                    if (btn_tmp) {
                        void* tc = il2cpp_object_get_class(btn_tmp);
                        void* st = il2cpp_class_get_method_from_name(tc, "set_text", 1);
                        if (st) { void* s = il2cpp_string_new("+"); void* a[] = { s }; il2cpp_runtime_invoke(st, btn_tmp, a, &exc); }
                    }
                }

                void* btn_comp = NULL;
                if (getcomp) {
                    void* btn_type2 = get_type_object(button_cls);
                    void* gc[] = { btn_type2 };
                    btn_comp = il2cpp_runtime_invoke(getcomp, plus_clone, gc, &exc);
                }
                if (btn_comp) {
                    void* bc = il2cpp_object_get_class(btn_comp);
                    void* f_onclick = il2cpp_class_get_field_from_name(bc, "m_OnClick");
                    if (f_onclick) { void* null_ptr = NULL; il2cpp_field_set_value(btn_comp, f_onclick, &null_ptr); }
                }
                g_plus_btns[i] = btn_comp;
                LOGI("  [+] button cloned for %s", g_sliders[i].label);
            }
        }

        LOGI("Row %d: %s = %.2f", i, g_sliders[i].label, g_sliders[i].value);
    }

    // Presets section
    float preset_y = 205.0f; // Start at same height as settings

    // Presets: EXACTLY the same as +/- buttons (copy-paste pattern)
    if (source_button_go) {
        // Header
        void* ph_args[] = { template_go };
        void* ph = il2cpp_runtime_invoke(instantiate, NULL, ph_args, &exc);
        if (ph && !exc) {
            void* ph_tf = get_transform(ph);
            set_parent(ph_tf, parent_tf);
            set_local_pos(ph_tf, -220, preset_y + 5, 0);
            void* ph_gc[] = { tmp_type };
            void* ph_tmp = getcomp ? il2cpp_runtime_invoke(getcomp, ph, ph_gc, &exc) : NULL;
            if (ph_tmp) {
                void* ptc = il2cpp_object_get_class(ph_tmp);
                void* pst = il2cpp_class_get_method_from_name(ptc, "set_text", 1);
                if (pst) { void* s = il2cpp_string_new("<b>-- PRESETS --</b>"); void* a[] = { s }; il2cpp_runtime_invoke(pst, ph_tmp, a, &exc); }
            }
        }

        for (int p = 0; p < NUM_PRESETS; p++) {
            float yp = preset_y - 25.0f - (32.0f * p);

            // Label (clone text template - same as settings labels)
            void* plbl_args[] = { template_go };
            void* plbl = il2cpp_runtime_invoke(instantiate, NULL, plbl_args, &exc);
            if (plbl && !exc) {
                void* plbl_tf = get_transform(plbl);
                set_parent(plbl_tf, parent_tf);
                set_local_pos(plbl_tf, -220, yp, 0);
                void* plbl_gc[] = { tmp_type };
                void* plbl_tmp = getcomp ? il2cpp_runtime_invoke(getcomp, plbl, plbl_gc, &exc) : NULL;
                if (plbl_tmp) {
                    void* ptc = il2cpp_object_get_class(plbl_tmp);
                    void* pst = il2cpp_class_get_method_from_name(ptc, "set_text", 1);
                    if (pst) { void* s = il2cpp_string_new(g_presets[p].name); void* a[] = { s }; il2cpp_runtime_invoke(pst, plbl_tmp, a, &exc); }
                }
            }

            // Button - EXACT same code as [-] button creation above
            void* pb_args[] = { source_button_go };
            void* pb_clone = il2cpp_runtime_invoke(instantiate, NULL, pb_args, &exc);
            if (!pb_clone || exc) continue;
            void* pb_tf = get_transform(pb_clone);
            set_parent(pb_tf, parent_tf);
            set_local_pos(pb_tf, -130, yp, 0);
            set_size_delta(pb_tf, 30, 30);

            // Set inner text to "GO" (same as setting "-" on minus buttons)
            void* gcic2 = il2cpp_class_get_method_from_name(cls_GameObject, "GetComponentInChildren", 1);
            if (gcic2) {
                void* gc3[] = { tmp_type };
                void* btn_tmp2 = il2cpp_runtime_invoke(gcic2, pb_clone, gc3, &exc);
                if (btn_tmp2) {
                    void* tc3 = il2cpp_object_get_class(btn_tmp2);
                    void* st3 = il2cpp_class_get_method_from_name(tc3, "set_text", 1);
                    if (st3) { void* s = il2cpp_string_new("GO"); void* a[] = { s }; il2cpp_runtime_invoke(st3, btn_tmp2, a, &exc); }
                }
            }

            // Get Button component, clear onClick (same as minus buttons)
            void* pb_comp = NULL;
            if (getcomp) {
                void* btn_type2 = get_type_object(button_cls);
                void* gc4[] = { btn_type2 };
                pb_comp = il2cpp_runtime_invoke(getcomp, pb_clone, gc4, &exc);
            }
            if (pb_comp) {
                void* pbc = il2cpp_object_get_class(pb_comp);
                void* f_oc = il2cpp_class_get_field_from_name(pbc, "m_OnClick");
                if (f_oc) { void* np = NULL; il2cpp_field_set_value(pb_comp, f_oc, &np); }
            }
            g_preset_btns[p] = pb_comp;
            LOGI("Preset %d: %s btn=%p", p, g_presets[p].name, pb_comp);
        }
    }

    LOGI("=== UI created: %d settings + %d presets ===", NUM_SLIDERS, NUM_PRESETS);
}

// ============ Button press detection with hold-to-accelerate ============
static void* f_isPointerDown = NULL;

static void update_text(int i) {
    if (!g_sliders[i].value_text) return;
    char buf[64];
    snprintf(buf, sizeof(buf), "%-10s %5.2f", g_sliders[i].label, g_sliders[i].value);
    void* tc = il2cpp_object_get_class(g_sliders[i].value_text);
    void* st = il2cpp_class_get_method_from_name(tc, "set_text", 1);
    if (st) {
        void* s = il2cpp_string_new(buf);
        void* a[] = { s };
        void* exc = NULL;
        il2cpp_runtime_invoke(st, g_sliders[i].value_text, a, &exc);
    }
}

static void apply_preset(int preset_idx) {
    for (int i = 0; i < NUM_SLIDERS; i++) {
        g_sliders[i].value = g_presets[preset_idx].values[i];
        update_text(i);
    }
    apply_settings();
    LOGI("Preset applied: %s", g_presets[preset_idx].name);
}

static void check_buttons_and_apply() {
    if (!f_isPointerDown) {
        void* selectable_cls = find_class("UnityEngine.UI", "Selectable");
        if (selectable_cls) {
            f_isPointerDown = il2cpp_class_get_field_from_name(selectable_cls, "<isPointerDown>k__BackingField");
            if (f_isPointerDown) LOGI("isPointerDown field found");
        }
        if (!f_isPointerDown) return;
    }

    // Hold-to-accelerate: track how long each button is held
    static int hold_frames[NUM_SLIDERS * 2] = {}; // [i*2]=minus, [i*2+1]=plus
    static int cooldown = 0;
    if (cooldown > 0) { cooldown--; return; }

    bool changed = false;

    for (int i = 0; i < NUM_SLIDERS; i++) {
        // Minus button
        if (g_minus_btns[i]) {
            bool down = false;
            il2cpp_field_get_value(g_minus_btns[i], f_isPointerDown, &down);
            if (down) {
                hold_frames[i*2]++;
                // Accelerate: first press = 1x step, after 5 frames = 2x, after 15 = 5x
                float mult = 1.0f;
                if (hold_frames[i*2] > 15) mult = 5.0f;
                else if (hold_frames[i*2] > 5) mult = 2.0f;

                g_sliders[i].value -= g_sliders[i].step * mult;
                if (g_sliders[i].value < g_sliders[i].min_val) g_sliders[i].value = g_sliders[i].min_val;
                changed = true;
                cooldown = (hold_frames[i*2] > 10) ? 1 : 3; // faster repeat when held
            } else {
                hold_frames[i*2] = 0;
            }
        }
        // Plus button
        if (g_plus_btns[i]) {
            bool down = false;
            il2cpp_field_get_value(g_plus_btns[i], f_isPointerDown, &down);
            if (down) {
                hold_frames[i*2+1]++;
                float mult = 1.0f;
                if (hold_frames[i*2+1] > 15) mult = 5.0f;
                else if (hold_frames[i*2+1] > 5) mult = 2.0f;

                g_sliders[i].value += g_sliders[i].step * mult;
                if (g_sliders[i].value > g_sliders[i].max_val) g_sliders[i].value = g_sliders[i].max_val;
                changed = true;
                cooldown = (hold_frames[i*2+1] > 10) ? 1 : 3;
            } else {
                hold_frames[i*2+1] = 0;
            }
        }
    }

    // Check preset buttons
    for (int p = 0; p < NUM_PRESETS; p++) {
        if (g_preset_btns[p]) {
            bool down = false;
            il2cpp_field_get_value(g_preset_btns[p], f_isPointerDown, &down);
            if (down) {
                apply_preset(p);
                cooldown = 10;
                return;
            }
        }
    }

    if (changed) {
        apply_settings();
        for (int i = 0; i < NUM_SLIDERS; i++) update_text(i);
    }
}

// ============ Method Hook ============

static int g_frame_count = 0;

static void hooked_update(void* thisPtr) {
    if (g_original_method) g_original_method(thisPtr);

    g_frame_count++;
    if (g_frame_count % 6 != 0) return; // ~15Hz

    if (!g_ui_created) {
        g_ui_created = true;
        create_ui();
        return;
    }

    // Check button presses and apply
    check_buttons_and_apply();

}

static bool install_hook() {
    void* target_cls = find_class("", "OVRManager");
    void* target_method = NULL;
    if (target_cls) {
        target_method = il2cpp_class_get_method_from_name(target_cls, "LateUpdate", 0);
        if (target_method) LOGI("Hooking OVRManager.LateUpdate");
    }
    if (!target_method) { LOGE("No hookable method"); return false; }

    void** method_ptr_addr = (void**)target_method;
    g_original_method = (OriginalMethodFn)*method_ptr_addr;
    LOGI("Original at %p, hook at %p", g_original_method, (void*)hooked_update);

    size_t page_size = sysconf(_SC_PAGESIZE);
    void* page_start = (void*)((size_t)method_ptr_addr & ~(page_size - 1));
    if (mprotect(page_start, page_size * 2, PROT_READ | PROT_WRITE) != 0) {
        LOGE("mprotect failed: %s", strerror(errno));
        return false;
    }
    *method_ptr_addr = (void*)hooked_update;
    LOGI("Hook installed!");
    return true;
}

// ============ Mod Thread ============

static void* mod_thread(void*) {
    LOGI("Mod thread started, waiting 25s...");
    sleep(25);

    if (!load_il2cpp()) { LOGE("IL2CPP failed"); return NULL; }
    load_config_file();

    for (int i = 0; i < 6; i++) {
        if (fetch_archetypes()) break;
        LOGI("Waiting for GameManager... (%d)", i);
        sleep(5);
    }

    if (g_archetype_count > 0) {
        apply_settings();
        LOGI("Patched %d configs", g_archetype_count);
    }

    if (!install_hook()) LOGE("Hook failed");
    LOGI("=== TOTF2 Mod v1.0 Ready ===");

    // Watch config file
    while (true) {
        sleep(5);
        struct stat st;
        static time_t last_mod = 0;
        if (stat(CONFIG_PATH, &st) == 0 && st.st_mtime != last_mod) {
            last_mod = st.st_mtime;
            load_config_file();
            if (g_archetype_count > 0) apply_settings();
            LOGI("Config reloaded, values updated");
        }
    }
    return NULL;
}

// ============ Unity NativeLoader JNI ============

static jboolean native_load(JNIEnv* env, jclass cls, jstring path) {
    const char* cpath = env->GetStringUTFChars(path, NULL);
    LOGI("NativeLoader.load: %s", cpath);
    char libpath[512];
    snprintf(libpath, sizeof(libpath), "%s/libil2cpp.so", cpath);
    void* il2cpp = dlopen(libpath, RTLD_NOW);
    if (!il2cpp) il2cpp = dlopen("libil2cpp.so", RTLD_NOW);
    if (il2cpp) LOGI("Loaded libil2cpp.so");
    snprintf(libpath, sizeof(libpath), "%s/libunity.so", cpath);
    void* unity = dlopen(libpath, RTLD_NOW);
    if (!unity) unity = dlopen("libunity.so", RTLD_NOW);
    if (unity) {
        typedef jint (*jni_fn)(JavaVM*, void*);
        jni_fn u = (jni_fn)dlsym(unity, "JNI_OnLoad");
        if (u) u(g_jvm, NULL);
        LOGI("Loaded libunity.so");
    }
    env->ReleaseStringUTFChars(path, cpath);
    return (il2cpp && unity) ? JNI_TRUE : JNI_FALSE;
}

static jboolean native_unload(JNIEnv* env, jclass cls) { return JNI_TRUE; }
static JNINativeMethod g_methods[] = {
    { (char*)"load",   (char*)"(Ljava/lang/String;)Z", (void*)native_load },
    { (char*)"unload", (char*)"()Z",                   (void*)native_unload },
};

extern "C" {
__attribute__((visibility("default")))
jint JNI_OnLoad(JavaVM* vm, void* reserved) {
    LOGI("=== TOTF2 Mod v1.0 (Sliders) ===");
    g_jvm = vm;
    JNIEnv* env = NULL;
    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) return JNI_VERSION_1_6;
    jclass cls = env->FindClass("com/unity3d/player/NativeLoader");
    if (cls) env->RegisterNatives(cls, g_methods, 2);
    pthread_t thread;
    pthread_create(&thread, NULL, mod_thread, NULL);
    pthread_detach(thread);
    return JNI_VERSION_1_6;
}
__attribute__((visibility("default")))
void JNI_OnUnload(JavaVM* vm, void* reserved) {}
}

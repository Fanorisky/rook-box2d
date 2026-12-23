#include <box2d/box2d.h>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <new>
#include <rook/plugin.h>

namespace {
using Host = RookPluginHostV1;
using Value = RookPluginValueV1;
using Error = RookPluginErrorV1;

// Box2D allocates world ids from one table shared by all instances of the library.
std::mutex worldSlots;

int32_t fail(Error* error, const char* message) noexcept {
    std::snprintf(error->message, sizeof(error->message), "%s", message);
    return 1;
}
int32_t ROOK_PLUGIN_CALL create(const Host* host, void** state, Error* error) noexcept {
    if (!host || host->struct_size < sizeof(*host) || host->abi_major != ROOK_PLUGIN_ABI_MAJOR)
        return fail(error, "incompatible host");
    *state = const_cast<Host*>(host);
    return 0;
}
void ROOK_PLUGIN_CALL destroy(void*) noexcept {}
void ROOK_PLUGIN_CALL releaseWorld(void* ptr) {
    auto* id = static_cast<b2WorldId*>(ptr);
    std::lock_guard lock(worldSlots);
    b2DestroyWorld(*id);
    delete id;
}
void ROOK_PLUGIN_CALL releaseBody(void* ptr) noexcept {
    auto* id = static_cast<b2BodyId*>(ptr);
    b2DestroyBody(*id); // Includes this body's collision shapes.
    delete id;
}

struct Call {
    const Host& host;
    const Value* args;
    Value& out;
    Error* error;

    template <typename T> T* get(const char* type) const {
        return static_cast<T*>(host.get(host.context, args[0].value.handle, type));
    }
    int32_t own(const char* type, void* data, RookPluginDestroyV1 release, uint64_t parent) const {
        auto token = host.own(host.context, type, data, release, parent);
        if (!token) {
            release(data);
            return fail(error, "cannot retain physics resource");
        }
        out.tag = ROOK_PLUGIN_HANDLE;
        out.value.handle = token;
        return 0;
    }
    bool range(int i, double low, double high) const {
        double d = args[i].value.floating;
        return std::isfinite(d) && d >= low && d <= high;
    }
    float number(int index) const { return static_cast<float>(args[index].value.floating); }
    int32_t world() const {
        if (!range(0, -1000, 1000) || !range(1, -1000, 1000)) return fail(error, "invalid gravity");
        auto def = b2DefaultWorldDef();
        def.gravity = {number(0), number(1)};
        auto* id = new b2WorldId{};
        {
            std::lock_guard lock(worldSlots);
            *id = b2CreateWorld(&def);
        }
        if (B2_IS_NULL((*id))) {
            delete id;
            return fail(error, "Box2D world capacity reached");
        }
        return own("World", id, releaseWorld, 0);
    }
    int32_t body() const {
        auto* world = get<b2WorldId>("World");
        if (!world) return fail(error, "invalid world");
        if (!range(1, -10000, 10000) || !range(2, -10000, 10000))
            return fail(error, "invalid position");
        auto def = b2DefaultBodyDef();
        def.position = {number(1), number(2)};
        def.type = args[3].value.boolean ? b2_dynamicBody : b2_staticBody;
        auto* id = new b2BodyId{b2CreateBody(*world, &def)};
        if (B2_IS_NULL((*id))) {
            delete id;
            return fail(error, "cannot create body");
        }
        return own("Body", id, releaseBody, args[0].value.handle);
    }
    template <bool circle> int32_t attach() const {
        auto* body = get<b2BodyId>("Body");
        if (!body) return fail(error, "invalid body");
        if (b2Body_GetShapeCount(*body) >= 64) return fail(error, "too many shapes on one body");
        if (!range(1, 0.01, 1000) || (!circle && !range(2, 0.01, 1000)))
            return fail(error, "invalid shape dimensions");
        constexpr int density = circle ? 2 : 3;
        if (!range(density, 0, 10000) || !range(density + 1, 0, 1))
            return fail(error, "invalid density or restitution");
        auto def = b2DefaultShapeDef();
        def.density = number(density);
        def.material.restitution = number(density + 1);
        b2ShapeId id;
        if constexpr (circle) {
            b2Circle shape{{0, 0}, number(1)};
            id = b2CreateCircleShape(*body, &def, &shape);
        } else {
            auto shape = b2MakeBox(number(1), number(2));
            id = b2CreatePolygonShape(*body, &def, &shape);
        }
        return B2_IS_NULL(id) ? fail(error, "cannot create shape") : 0;
    }
    int32_t step() const {
        auto* world = get<b2WorldId>("World");
        if (!world) return fail(error, "invalid world");
        auto substeps = args[2].value.integer;
        if (!range(1, 0.000001, 0.1) || substeps < 1 || substeps > 16)
            return fail(error, "invalid timestep or substep count");
        b2World_Step(*world, number(1), static_cast<int>(substeps));
        return 0;
    }
    int32_t velocity() const {
        auto* body = get<b2BodyId>("Body");
        if (!body) return fail(error, "invalid body");
        if (!range(1, -1000, 1000) || !range(2, -1000, 1000))
            return fail(error, "invalid velocity");
        b2Body_SetLinearVelocity(*body, {number(1), number(2)});
        return 0;
    }
    template <int axis> int32_t coordinate() const {
        auto* body = get<b2BodyId>("Body");
        if (!body) return fail(error, "invalid body");
        auto position = b2Body_GetPosition(*body);
        out.tag = ROOK_PLUGIN_FLOAT;
        out.value.floating = axis == 0   ? position.x
                             : axis == 1 ? position.y
                                         : b2Rot_GetAngle(b2Body_GetRotation(*body));
        return 0;
    }
    int32_t close() const {
        int rc = host.close(host.context, args[0].value.handle);
        if (rc == -2) return fail(error, "destroy all bodies before closing the world");
        return rc ? fail(error, "invalid physics resource") : 0;
    }
};

// The runtime has already checked every argument against the descriptor.
template <unsigned arity, auto method>
int32_t ROOK_PLUGIN_CALL invoke(void* state, const Value* args, uint32_t count, Value* out,
                                Error* error) noexcept {
    if (!state || count != arity) return fail(error, "invalid Box2D call");
    try {
        Call call{*static_cast<const Host*>(state), args, *out, error};
        return (call.*method)();
    } catch (...) {
        return fail(error, "Box2D host operation failed");
    }
}
} // namespace

#define WORLD "Handle<box2d.World>"
#define BODY "Handle<box2d.Body>"
#define BIND(name, signature, count, method)                                                       \
    ROOK_PLUGIN_FUNCTION(name, signature, (invoke<count, &Call::method>))
ROOK_PLUGIN_ENTRY(box2d) {
    static const RookPluginFunctionV1 exports[] = {
        BIND("world", WORLD "(Float,Float)", 2, world),
        BIND("body", BODY "(" WORLD ",Float,Float,Bool)", 4, body),
        BIND("box", "Void(" BODY ",Float,Float,Float,Float)", 5, attach<false>),
        BIND("circle", "Void(" BODY ",Float,Float,Float)", 4, attach<true>),
        BIND("step", "Void(" WORLD ",Float,Int)", 3, step),
        BIND("setVelocity", "Void(" BODY ",Float,Float)", 3, velocity),
        BIND("x", "Float(" BODY ")", 1, coordinate<0>),
        BIND("y", "Float(" BODY ")", 1, coordinate<1>),
        BIND("angle", "Float(" BODY ")", 1, coordinate<2>),
        BIND("destroyBody", "Void(" BODY ")", 1, close),
        BIND("close", "Void(" WORLD ")", 1, close),
    };
    static const RookPluginDescriptorV1 descriptor = {ROOK_PLUGIN_HEADER,
                                                      "box2d",
                                                      "1.0.0",
                                                      sizeof(exports) / sizeof(*exports),
                                                      exports,
                                                      create,
                                                      destroy,
                                                      0,
                                                      nullptr};
    return &descriptor;
}

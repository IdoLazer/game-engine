#pragma once

#include <any>
#include <concepts>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../Graphics/Color.h"
#include "../Math/Vec2.h"
#include "../Utilities/StringUtils.h"

namespace Engine
{
    class Entity;

    template <typename T>
    class EntityHandle;

    // Turns a scene file's text into a property value. Specialize it to make properties of your own
    // type settable from a file:
    //   template <> struct Engine::PropertyParser<MyType>
    //   { static std::optional<MyType> Parse(std::string_view text); };
    template <typename T>
    struct PropertyParser;

    template <typename T>
    concept ParsableProperty = requires(std::string_view text) {
        { PropertyParser<T>::Parse(text) } -> std::same_as<std::optional<T>>;
    };

    template <> struct PropertyParser<float>       { static std::optional<float> Parse(std::string_view text); };
    template <> struct PropertyParser<int>         { static std::optional<int> Parse(std::string_view text); };
    template <> struct PropertyParser<bool>        { static std::optional<bool> Parse(std::string_view text); };
    template <> struct PropertyParser<std::string> { static std::optional<std::string> Parse(std::string_view text); };
    template <> struct PropertyParser<Vec2>        { static std::optional<Vec2> Parse(std::string_view text); };
    template <> struct PropertyParser<Color>       { static std::optional<Color> Parse(std::string_view text); };

    // One element per line, since an element such as a Vec2 has commas of its own.
    template <ParsableProperty T>
    struct PropertyParser<std::vector<T>>
    {
        static std::optional<std::vector<T>> Parse(std::string_view text)
        {
            std::vector<T> elements;

            for (std::string_view line : SplitNonBlankLines(text))
            {
                std::optional<T> element = PropertyParser<T>::Parse(line);
                if (!element)
                    return std::nullopt;

                elements.push_back(std::move(*element));
            }

            return elements;
        }
    };

    // What a reference's text parses to: the names of the entities it refers to, which the scene turns
    // into handles once every entity exists. SceneData fills in the document and line they came from.
    struct UnresolvedReference
    {
        std::vector<std::string> names;
        std::string sourceName;
        int line{0};

        std::function<bool(Entity *)> canReferTo;
        // The property's value, referring to the entities found for `names`.
        std::function<std::any(const std::vector<Entity *> &)> makeValue;
    };

    // Splits a reference's text at its commas. Null if a name is blank.
    std::optional<std::vector<std::string>> ParseReferenceNames(std::string_view text);

    // Turns a reference property's text into an UnresolvedReference.
    template <typename T>
    struct ReferenceParser;

    template <typename T>
    concept ReferenceProperty = requires(std::string_view text) {
        { ReferenceParser<T>::Parse(text) } -> std::same_as<std::optional<UnresolvedReference>>;
    };

    // A handle names exactly one entity.
    template <typename T>
    struct ReferenceParser<EntityHandle<T>>
    {
        static std::optional<UnresolvedReference> Parse(std::string_view text)
        {
            std::optional<std::vector<std::string>> names = ParseReferenceNames(text);
            if (!names || names->size() != 1)
                return std::nullopt;

            return UnresolvedReference{
                .names = std::move(*names),
                .canReferTo = [](Entity *entity) { return EntityHandle<T>(entity).Get() != nullptr; },
                .makeValue = [](const std::vector<Entity *> &entities) -> std::any
                {
                    return EntityHandle<T>(entities.empty() ? nullptr : entities.front());
                },
            };
        }
    };

    // A list of handles names its entities on one line, separated by commas, since a name has no
    // commas of its own.
    template <typename T>
    struct ReferenceParser<std::vector<EntityHandle<T>>>
    {
        static std::optional<UnresolvedReference> Parse(std::string_view text)
        {
            std::optional<std::vector<std::string>> names = ParseReferenceNames(text);
            if (!names)
                return std::nullopt;

            return UnresolvedReference{
                .names = std::move(*names),
                .canReferTo = [](Entity *entity) { return EntityHandle<T>(entity).Get() != nullptr; },
                .makeValue = [](const std::vector<Entity *> &entities) -> std::any
                {
                    return std::vector<EntityHandle<T>>(entities.begin(), entities.end());
                },
            };
        }
    };

    // Null for a type with no text form, such as a raw pointer - properties of that type stay
    // assigned in code.
    template <typename T>
    std::function<std::any(std::string_view)> MakePropertyParser()
    {
        if constexpr (ReferenceProperty<T>)
        {
            return [](std::string_view text) -> std::any
            {
                std::optional<UnresolvedReference> reference = ReferenceParser<T>::Parse(text);
                return reference.has_value() ? std::any(*reference) : std::any{};
            };
        }
        else if constexpr (ParsableProperty<T>)
        {
            return [](std::string_view text) -> std::any
            {
                std::optional<T> parsed = PropertyParser<T>::Parse(text);
                return parsed.has_value() ? std::any(*parsed) : std::any{};
            };
        }
        else
        {
            return nullptr;
        }
    }
}

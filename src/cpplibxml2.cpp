#include "cpplibxml2.hpp"

#include "helper.hpp"

#include <functional>
#include <libxml/parser.h>
#include <libxml/tree.h>

#include <memory>

namespace cpplibxml2
{

struct Doc::Impl
{
    xmlDocPtr_t doc;
};

Doc::Doc() : impl(std::make_unique<Impl>())
{
}

Doc::Doc(Doc &&) noexcept = default;

Doc::~Doc() = default;

Doc &Doc::operator=(Doc &&) noexcept = default;

std::expected<Doc, RuntimeError> Doc::parseFile(const std::filesystem::path &path, ParserOptions options) noexcept
{
    // Initialize the library and check potential ABI mismatches
    LIBXML_TEST_VERSION

    if (!std::filesystem::exists(path))
        return std::unexpected{RuntimeError{"Document don't exist."}};

    auto doc = xmlDocPtr_t(xmlReadFile(path.string().c_str(), nullptr, static_cast<int>(options)));

    if (!doc)
    {
        return std::unexpected{RuntimeError{"Document not parsed successfully."}};
    }

    auto result = Doc{};
    result.impl->doc = std::move(doc);

    return result;
}

std::expected<Doc, RuntimeError> Doc::parse(const std::string_view input, ParserOptions options) noexcept
{
    // Initialize the library and check potential ABI mismatches
    LIBXML_TEST_VERSION

    if (input.empty())
        return std::unexpected{RuntimeError{"Document is empty."}};

    auto doc = xmlDocPtr_t(
        xmlReadMemory(input.data(), static_cast<int>(input.size()), nullptr, nullptr, static_cast<int>(options)));

    if (!doc)
    {
        return std::unexpected{RuntimeError{"Document not parsed successfully."}};
    }

    auto result = Doc{};
    result.impl->doc = std::move(doc);

    return result;
}

struct Node::Impl
{
    xmlNodePtr node;
};

struct Attribute::Impl
{
    xmlAttrPtr attr;
};

Attribute::Attribute() : impl(std::make_unique<Impl>())
{
}

Attribute::Attribute(Attribute &&) noexcept = default;

Attribute::~Attribute() = default;

Attribute &Attribute::operator=(Attribute &&) noexcept = default;

std::expected<Node, RuntimeError> Doc::root() const noexcept
{
    const auto root = xmlDocGetRootElement(this->impl->doc.get());
    if (!root)
        return std::unexpected{RuntimeError{"Document has no root node."}};

    auto rootNode = Node{};
    rootNode.impl->node = root;
    return rootNode;
}
std::expected<std::string, RuntimeError> Doc::dump(const bool addWhiteSpaces, const Format format) const noexcept
{
    if (!this->impl->doc)
        return std::unexpected{RuntimeError{"Document is null."}};

    xmlChar *buffer = nullptr;
    int size = -1;
    xmlDocDumpFormatMemoryEnc(this->impl->doc.get(), &buffer, &size, to_string(format).c_str(), addWhiteSpaces ? 1 : 0);
    if (!buffer)
        return std::unexpected{RuntimeError{"Failed to dump document."}};

    std::string result(reinterpret_cast<const char *>(buffer), static_cast<std::string::size_type>(size));
    return result;
}

std::expected<void, RuntimeError> Doc::saveToFile(const std::filesystem::path &path, const bool addWhiteSpaces,
                                                  const Format format) const noexcept
{
    if (!this->impl->doc)
        return std::unexpected{RuntimeError{"Document is null."}};

    const std::string encoding = to_string(format);
    const int formatFlag = addWhiteSpaces ? 1 : 0;

    const int rc = xmlSaveFormatFileEnc(path.string().c_str(), this->impl->doc.get(), encoding.c_str(), formatFlag);

    if (rc == -1)
        return std::unexpected{RuntimeError{"Failed to write XML document to file."}};

    return {};
}

Node::Node() : impl(std::make_unique<Impl>())
{
}

Node::Node(Node &&) noexcept = default;

Node::~Node() = default;

Node &Node::operator=(Node &&) noexcept = default;

std::expected<std::string_view, RuntimeError> Node::name() const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node is null."}};
    return std::string_view{reinterpret_cast<const char *>(this->impl->node->name)};
}

std::expected<Node, RuntimeError> Node::findChild(const std::string_view name) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    for (auto node = this->impl->node->children; node; node = node->next)
    {
        if (node->type != XML_ELEMENT_NODE)
            continue;

        if (std::string{reinterpret_cast<const char *>(node->name)} == name)
        {
            auto rootNode = Node{};
            rootNode.impl->node = node;
            return rootNode;
        }
    }
    return std::unexpected{RuntimeError{"Node not found."}};
}

std::expected<Node, RuntimeError> Node::findChild(const std::string_view name,
                                                  const std::string_view nsUri) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node is null."}};

    for (auto node = this->impl->node->children; node; node = node->next)
    {
        if (node->type != XML_ELEMENT_NODE)
            continue;

        const std::string_view localName = reinterpret_cast<const char *>(node->name);
        const std::string_view href = node->ns && node->ns->href ? reinterpret_cast<const char *>(node->ns->href) : "";

        if (name == localName && nsUri == href)
        {
            auto rootNode = Node{};
            rootNode.impl->node = node;
            return rootNode;
        }
    }

    return std::unexpected{RuntimeError{"Namespaced node not found."}};
}

std::expected<std::vector<Node>, RuntimeError> Node::getChildren() const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node is null."}};

    std::vector<Node> result;
    for (auto node = this->impl->node->children; node; node = node->next)
    {
        if (node->type != XML_ELEMENT_NODE)
            continue;

        auto rootNode = Node{};
        rootNode.impl->node = node;
        result.emplace_back(std::move(rootNode));
    }

    return result;
}

using xmlChar_t = std::unique_ptr<xmlChar, decltype([](xmlChar *in) { xmlFree(in); })>;

std::expected<std::string, RuntimeError> Node::value() const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node is null."}};
    const auto content = xmlChar_t{xmlNodeGetContent(this->impl->node)};
    if (!content)
        return std::unexpected{RuntimeError{"Failed to get node content."}};

    std::string result(reinterpret_cast<const char *>(content.get()));
    return result;
}

std::expected<float, InvalidArgument> Node::valueAsFloat() const
{
    auto lambda = [](const std::string &in) { return std::stof(in); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, float>(lambda, std::move(in)); });
}

std::expected<double, InvalidArgument> Node::valueAsDouble() const
{
    auto lambda = [](const std::string &in) { return std::stod(in); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, double>(lambda, std::move(in)); });
}

std::expected<int, InvalidArgument> Node::valueAsInt(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stoi(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, int>(lambda, std::move(in)); });
}

std::expected<long, InvalidArgument> Node::valueAsLong(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stol(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, long>(lambda, std::move(in)); });
}

std::expected<long long, InvalidArgument> Node::valueAsLongLong(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stoll(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, long long>(lambda, std::move(in)); });
}
std::expected<std::pair<std::string_view, std::string_view>, RuntimeError> Node::findProperty(
    const std::string_view name) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    for (auto node = this->impl->node->properties; node; node = node->next)
    {
        if (auto nodeName = std::string_view{reinterpret_cast<const char *>(node->name)}; nodeName == name)
        {
            return std::pair<std::string_view, std::string_view>{
                nodeName, node->children ? reinterpret_cast<const char *>(node->children->content) : ""};
        }
    }
    return std::unexpected{RuntimeError{"Property not found."}};
}

std::vector<std::pair<std::string_view, std::string_view>> Node::getProperties() const noexcept
{
    if (!this->impl->node)
        return {};

    std::vector<std::pair<std::string_view, std::string_view>> result;
    for (auto node = this->impl->node->properties; node; node = node->next)
    {
        result.emplace_back(std::string_view{reinterpret_cast<const char *>(node->name)},
                            node->children ? reinterpret_cast<const char *>(node->children->content) : "");
    }

    return result;
}

std::pair<std::string_view, std::string_view> Node::getNamespace() const noexcept
{
    if (!this->impl->node)
        return {};
    if (this->impl->node->ns)
    {
        return {std::string_view{reinterpret_cast<const char *>(this->impl->node->ns->prefix)},
                std::string_view{reinterpret_cast<const char *>(this->impl->node->ns->href)}};
    }

    return {};
}

std::expected<Node, RuntimeError> Node::addChild(const std::string_view name) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};

    const auto child = xmlNewNode(nullptr, reinterpret_cast<const unsigned char *>(name.data()));

    if (!child)
        return std::unexpected{RuntimeError{"Failed to create node."}};

    const auto newNode = xmlAddChild(this->impl->node, child);
    if (!newNode)
        return std::unexpected{RuntimeError{"Failed to add node."}};

    auto rootNode = Node{};
    rootNode.impl->node = newNode;
    return rootNode;
}

std::expected<void, RuntimeError> Node::addValue(const std::string_view value) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};

    const auto res = xmlNodeSetContent(this->impl->node, reinterpret_cast<const unsigned char *>(value.data()));
    if (res == 1)
        return std::unexpected{RuntimeError{"Failed to add value."}};
    if (res == -1)
        return std::unexpected{RuntimeError{"Memory allocation to add this value failed"}};

    return {};
}

std::expected<void, RuntimeError> Node::addNamespace(const std::string_view prefix,
                                                     const std::string_view uri) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    const auto ns = xmlNewNs(this->impl->node, reinterpret_cast<const unsigned char *>(uri.data()),
                             reinterpret_cast<const unsigned char *>(prefix.data()));
    if (!ns)
        return std::unexpected{RuntimeError{"Failed to add namespace."}};
    xmlSetNs(this->impl->node, ns);

    return {};
}

std::expected<void, RuntimeError> Node::removeNamespace() const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    xmlSetNs(this->impl->node, nullptr);

    return {};
}

std::expected<Attribute, RuntimeError> Node::findAttribute(const std::string_view name) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    for (auto attr = this->impl->node->properties; attr; attr = attr->next)
    {
        if (auto attrName = std::string_view{reinterpret_cast<const char *>(attr->name)}; attrName == name)
        {
            auto attribute = Attribute{};
            attribute.impl->attr = attr;
            return attribute;
        }
    }
    return std::unexpected{RuntimeError{"Attribute not found."}};
}

std::expected<std::vector<Attribute>, RuntimeError> Node::getAttributes() const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node is null."}};

    std::vector<Attribute> result;
    for (auto attr = this->impl->node->properties; attr; attr = attr->next)
    {
        auto attribute = Attribute{};
        attribute.impl->attr = attr;
        result.emplace_back(std::move(attribute));
    }

    return result;
}

std::expected<std::string_view, RuntimeError> Attribute::name() const noexcept
{
    if (!this->impl->attr)
        return std::unexpected{RuntimeError{"Attribute is null."}};
    return std::string_view{reinterpret_cast<const char *>(this->impl->attr->name)};
}

std::expected<std::string, RuntimeError> Attribute::value() const noexcept
{
    if (!this->impl->attr)
        return std::unexpected{RuntimeError{"Attribute is null."}};
    const auto content = xmlChar_t{xmlNodeListGetString(this->impl->attr->doc, this->impl->attr->children, 1)};
    if (!content)
        return std::unexpected{RuntimeError{"Failed to get attribute value."}};

    std::string result(reinterpret_cast<const char *>(content.get()));
    return result;
}

std::expected<float, InvalidArgument> Attribute::valueAsFloat() const
{
    auto lambda = [](const std::string &in) { return std::stof(in); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, float>(lambda, std::move(in)); });
}

std::expected<double, InvalidArgument> Attribute::valueAsDouble() const
{
    auto lambda = [](const std::string &in) { return std::stod(in); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, double>(lambda, std::move(in)); });
}

std::expected<int, InvalidArgument> Attribute::valueAsInt(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stoi(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, int>(lambda, std::move(in)); });
}

std::expected<long, InvalidArgument> Attribute::valueAsLong(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stol(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, long>(lambda, std::move(in)); });
}

std::expected<long long, InvalidArgument> Attribute::valueAsLongLong(int base) const
{
    auto lambda = [base](const std::string &in) { return std::stoll(in, nullptr, base); };
    return this->value()
        .transform_error([](auto &&in) { return InvalidArgument{std::string{in.what()}}; })
        .and_then([lambda](std::string &&in) { return to_value<std::string, long long>(lambda, std::move(in)); });
}

std::pair<std::string_view, std::string_view> Attribute::getNamespace() const noexcept
{
    if (!this->impl->attr)
        return {};
    if (this->impl->attr->ns)
    {
        return {std::string_view{reinterpret_cast<const char *>(this->impl->attr->ns->prefix)},
                std::string_view{reinterpret_cast<const char *>(this->impl->attr->ns->href)}};
    }

    return {};
}

struct DocBuilder::Impl
{
    xmlDocPtr_t doc;
};

DocBuilder::DocBuilder() : impl(std::make_unique<Impl>())
{
}

DocBuilder::DocBuilder(DocBuilder &&) noexcept = default;

DocBuilder::~DocBuilder() = default;

DocBuilder &DocBuilder::operator=(DocBuilder &&) noexcept = default;

std::expected<DocBuilder, RuntimeError> DocBuilder::create(const std::string_view rootName) noexcept
{
    if (rootName.empty())
        return std::unexpected{RuntimeError{"Root name is empty."}};

    auto doc = xmlDocPtr_t{xmlNewDoc(reinterpret_cast<const unsigned char *>("1.0"))};
    if (!doc)
        return std::unexpected{RuntimeError{"Failed to create document."}};

    const auto root = xmlNewNode(nullptr, reinterpret_cast<const unsigned char *>(rootName.data()));
    if (!root)
        return std::unexpected{RuntimeError{"Failed to create root node."}};

    xmlDocSetRootElement(doc.get(), root);

    auto builder = DocBuilder{};
    builder.impl->doc = std::move(doc);
    return builder;
}

std::expected<DocBuilder, RuntimeError> DocBuilder::from(const Doc &templateDoc) noexcept
{
    if (!templateDoc.impl || !templateDoc.impl->doc)
        return std::unexpected{RuntimeError{"Template document is null."}};

    auto copy = xmlDocPtr_t{xmlCopyDoc(templateDoc.impl->doc.get(), 1)};
    if (!copy)
        return std::unexpected{RuntimeError{"Failed to copy template document."}};

    auto builder = DocBuilder{};
    builder.impl->doc = std::move(copy);
    return builder;
}

std::expected<Node, RuntimeError> DocBuilder::root() const noexcept
{
    if (!this->impl || !this->impl->doc)
        return std::unexpected{RuntimeError{"Document is null."}};

    const auto root = xmlDocGetRootElement(this->impl->doc.get());
    if (!root)
        return std::unexpected{RuntimeError{"Document has no root node."}};

    auto rootNode = Node{};
    rootNode.impl->node = root;
    return rootNode;
}

std::expected<Doc, RuntimeError> DocBuilder::build() const noexcept
{
    if (!this->impl || !this->impl->doc)
        return std::unexpected{RuntimeError{"Document is null."}};

    auto copy = xmlDocPtr_t{xmlCopyDoc(this->impl->doc.get(), 1)};
    if (!copy)
        return std::unexpected{RuntimeError{"Failed to build document."}};

    auto result = Doc{};
    result.impl->doc = std::move(copy);
    return result;
}

std::expected<void, RuntimeError> Node::setAttribute(const std::string_view name,
                                                     const std::string_view value) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    if (name.empty())
        return std::unexpected{RuntimeError{"Attribute name is empty."}};

    const auto attr = xmlSetProp(this->impl->node, reinterpret_cast<const unsigned char *>(name.data()),
                                 reinterpret_cast<const unsigned char *>(value.data()));
    if (!attr)
        return std::unexpected{RuntimeError{"Failed to set attribute."}};

    return {};
}

std::expected<void, RuntimeError> Node::removeAttribute(const std::string_view name) const noexcept
{
    if (!this->impl->node)
        return std::unexpected{RuntimeError{"Node not found."}};
    if (name.empty())
        return std::unexpected{RuntimeError{"Attribute name is empty."}};

    const auto attr = xmlHasProp(this->impl->node, reinterpret_cast<const unsigned char *>(name.data()));
    if (!attr)
        return std::unexpected{RuntimeError{"Attribute not found."}};

    if (xmlRemoveProp(attr) != 0)
        return std::unexpected{RuntimeError{"Failed to remove attribute."}};

    return {};
}
} // namespace cpplibxml2

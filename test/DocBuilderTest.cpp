#include <gtest/gtest.h>

#include <cpplibxml2.hpp>

TEST(DocBuilder, CreateAndBuild)
{
    auto builderRes = cpplibxml2::DocBuilder::create("catalog");
    ASSERT_TRUE(builderRes);
    auto builder = std::move(builderRes.value());

    const auto rootRes = builder.root();
    ASSERT_TRUE(rootRes);

    const auto setRes = rootRes.value().setAttribute("id", "1");
    ASSERT_TRUE(setRes) << setRes.error().what();

    const auto buildRes = builder.build();
    ASSERT_TRUE(buildRes);

    const auto builtRoot = buildRes.value().root();
    ASSERT_TRUE(builtRoot);
    const auto attr = builtRoot.value().findAttribute("id");
    ASSERT_TRUE(attr);
    ASSERT_TRUE(attr.value().value());
    EXPECT_STREQ(attr.value().value().value().c_str(), "1");
}

TEST(DocBuilder, FromTemplateCreatesNewDoc)
{
    const auto docRes = cpplibxml2::Doc::parse(R"(<?xml version="1.0"?><catalog><price>1</price></catalog>)");
    ASSERT_TRUE(docRes);

    auto builderRes = cpplibxml2::DocBuilder::from(docRes.value());
    ASSERT_TRUE(builderRes);
    auto builder = std::move(builderRes.value());

    const auto rootRes = builder.root();
    ASSERT_TRUE(rootRes);
    const auto newNode = rootRes.value().addChild("extra");
    ASSERT_TRUE(newNode);
    const auto addValueRes = newNode.value().addValue("data");
    ASSERT_TRUE(addValueRes) << addValueRes.error().what();

    const auto builtRes = builder.build();
    ASSERT_TRUE(builtRes);

    const auto builtRoot = builtRes.value().root();
    ASSERT_TRUE(builtRoot);
    const auto builtChild = builtRoot.value().findChild("extra");
    ASSERT_TRUE(builtChild);

    const auto originalRoot = docRes.value().root();
    ASSERT_TRUE(originalRoot);
    const auto missingChild = originalRoot.value().findChild("extra");
    EXPECT_FALSE(missingChild);
}

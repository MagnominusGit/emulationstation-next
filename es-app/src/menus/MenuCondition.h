#pragma once
#ifndef ES_APP_MENUS_MENU_CONDITION_H
#define ES_APP_MENUS_MENU_CONDITION_H

#include <functional>
#include <memory>
#include <string>

// The `if` expression language of config-driven menus.
//
//   expr := or
//   or   := and ( "||" and )*
//   and  := not ( "&&" not )*
//   not  := "!" not | "(" expr ")" | test
//
// Tests: env:NAME  env:NAME=v  env:NAME~v  exists:/path  conf:key  conf:key=v
//        setting:Name  setting:Name=v  value:id  value:id=v  cmd:command
//        builtin:name  true  false
// In scoped menus (see MenuScope.h) also: feature:name  custom-feature:name  global-feature:name  system:name
// "and", "or" and "not" can be used instead of "&&", "||" and "!" ("&" must be written "&amp;" in XML).
// A test runs until the next "&&", "||", ")" or spaced "and"/"or", so values can't contain those.

namespace menus
{
	struct ConditionContext
	{
		// Current value of another entry in the same menu. Returns false if there is no such entry.
		// `truthy` says whether the entry counts as "on" (switch on, or a non-empty, non-zero value).
		std::function<bool(const std::string& id, std::string& value, bool& truthy)> valueOf;

		// Evaluates a scope test (feature:, custom-feature:, global-feature:, system:). Unset outside menus: false.
		std::function<bool(const std::string& kind, const std::string& arg)> scopeTest;
	};

	class Condition
	{
	public:
		virtual ~Condition() {}
		virtual bool eval(const ConditionContext& ctx) const = 0;

		// Returns nullptr and sets `error` on a syntax error.
		static std::shared_ptr<Condition> parse(const std::string& expression, std::string& error);
	};

	// Parses and evaluates. An empty expression is true; a syntax error is logged and is false.
	bool evaluateCondition(const std::string& expression, const ConditionContext& ctx);

	// "1", "true", "on", "yes" (case-insensitive).
	bool isTruthy(const std::string& value);
}

#endif // ES_APP_MENUS_MENU_CONDITION_H

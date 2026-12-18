#include "menus/MenuCondition.h"

#include "menus/MenuBuiltins.h"
#include "menus/MenuScope.h"
#include "menus/MenuCommand.h"
#include "Log.h"
#include "Settings.h"
#include "SystemConf.h"
#include "utils/FileSystemUtil.h"
#include "utils/StringUtil.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace menus
{
	namespace
	{
		std::string trim(const std::string& s)
		{
			size_t start = s.find_first_not_of(" \t\r\n");
			if (start == std::string::npos)
				return "";

			size_t end = s.find_last_not_of(" \t\r\n");
			return s.substr(start, end - start + 1);
		}

		// Splits "name=value" or "name~value". op is '=', '~' or 0 when there is no operator.
		void splitTest(const std::string& arg, std::string& name, char& op, std::string& value)
		{
			size_t pos = arg.find_first_of("=~");
			if (pos == std::string::npos)
			{
				name = arg;
				op = 0;
				value.clear();
				return;
			}

			name = arg.substr(0, pos);
			op = arg[pos];
			value = arg.substr(pos + 1);
		}

		class ConstCondition : public Condition
		{
		public:
			ConstCondition(bool value) : mValue(value) {}
			bool eval(const ConditionContext&) const override { return mValue; }

		private:
			bool mValue;
		};

		class NotCondition : public Condition
		{
		public:
			NotCondition(std::shared_ptr<Condition> inner) : mInner(inner) {}
			bool eval(const ConditionContext& ctx) const override { return !mInner->eval(ctx); }

		private:
			std::shared_ptr<Condition> mInner;
		};

		class BinaryCondition : public Condition
		{
		public:
			BinaryCondition(bool isAnd, std::shared_ptr<Condition> left, std::shared_ptr<Condition> right) : mAnd(isAnd), mLeft(left), mRight(right) {}

			bool eval(const ConditionContext& ctx) const override
			{
				if (mAnd)
					return mLeft->eval(ctx) && mRight->eval(ctx);

				return mLeft->eval(ctx) || mRight->eval(ctx);
			}

		private:
			bool mAnd;
			std::shared_ptr<Condition> mLeft;
			std::shared_ptr<Condition> mRight;
		};

		class TestCondition : public Condition
		{
		public:
			TestCondition(const std::string& kind, const std::string& arg) : mKind(kind), mArg(arg)
			{
				splitTest(arg, mName, mOp, mValue);
			}

			bool eval(const ConditionContext& ctx) const override
			{
				if (mKind == "env")
				{
					const char* raw = std::getenv(mName.c_str());
					std::string env = raw == nullptr ? "" : raw;

					if (mOp == '=') return env == mValue;
					if (mOp == '~') return env.find(mValue) != std::string::npos;
					return env == "true";
				}

				if (mKind == "exists")
					return Utils::FileSystem::exists(mArg);

				if (mKind == "conf")
				{
					std::string conf = SystemConf::getInstance()->get(mName);
					if (mOp == '=') return conf == mValue;
					if (mOp == '~') return conf.find(mValue) != std::string::npos;
					return isTruthy(conf);
				}

				if (mKind == "setting")
					return evalSetting();

				if (mKind == "value")
				{
					std::string value;
					bool truthy = false;
					if (!ctx.valueOf || !ctx.valueOf(mName, value, truthy))
						return false;

					if (mOp == '=') return value == mValue;
					if (mOp == '~') return value.find(mValue) != std::string::npos;
					return truthy;
				}

				if (mKind == "cmd")
					return runCommand(mArg).ok();

				if (mKind == "feature" || mKind == "custom-feature" || mKind == "global-feature" || mKind == "system")
					return ctx.scopeTest && ctx.scopeTest(mKind, mArg);

				if (mKind == "builtin")
				{
					bool known = false;
					bool result = MenuBuiltins::evalPredicate(mArg, known);
					if (!known)
					{
						LOG(LogWarning) << "Menus: unknown predicate builtin:" << mArg;
					}

					return result;
				}

				return false;
			}

		private:
			bool evalSetting() const
			{
				auto settings = Settings::getInstance();
				auto type = settings->getSettingType(mName);

				std::string current;
				switch (type)
				{
				case SettingType::Bool: current = settings->getBool(mName) ? "true" : "false"; break;
				case SettingType::Int: current = std::to_string(settings->getInt(mName)); break;
				case SettingType::Float: current = std::to_string(settings->getFloat(mName)); break;
				default: current = settings->getString(mName); break;
				}

				if (mOp == '=')
				{
					if (type == SettingType::Bool)
						return isTruthy(current) == isTruthy(mValue);

					return current == mValue;
				}

				if (mOp == '~')
					return current.find(mValue) != std::string::npos;

				return isTruthy(current);
			}

			std::string mKind;
			std::string mArg;
			std::string mName;
			char mOp;
			std::string mValue;
		};

		class Parser
		{
		public:
			Parser(const std::string& text) : mText(text), mPos(0) {}

			std::shared_ptr<Condition> parse(std::string& error)
			{
				auto result = parseOr(error);
				if (result == nullptr)
					return nullptr;

				skipSpaces();
				if (mPos < mText.size())
				{
					error = "unexpected '" + mText.substr(mPos) + "'";
					return nullptr;
				}

				return result;
			}

		private:
			void skipSpaces()
			{
				while (mPos < mText.size() && (mText[mPos] == ' ' || mText[mPos] == '\t' || mText[mPos] == '\n' || mText[mPos] == '\r'))
					mPos++;
			}

			bool peek(const char* token)
			{
				skipSpaces();
				return mText.compare(mPos, strlen(token), token) == 0;
			}

			// A word operator (and, or, not) must stand alone.
			bool wordAt(size_t pos, const char* word) const
			{
				size_t len = strlen(word);
				if (mText.compare(pos, len, word) != 0)
					return false;

				size_t next = pos + len;
				return next >= mText.size() || mText[next] == ' ' || mText[next] == '\t' || mText[next] == '(' || mText[next] == '!';
			}

			// Consumes "&&"/"and" (or "||"/"or") if it is next.
			bool takeOperator(const char* symbol, const char* word)
			{
				skipSpaces();
				if (mText.compare(mPos, strlen(symbol), symbol) == 0)
				{
					mPos += strlen(symbol);
					return true;
				}

				if (wordAt(mPos, word))
				{
					mPos += strlen(word);
					return true;
				}

				return false;
			}

			// True if a test that started earlier ends here: at "&&", "||", ")" or a spaced "and"/"or".
			bool testEndsAt(size_t pos) const
			{
				char c = mText[pos];
				if (c == ')' || mText.compare(pos, 2, "&&") == 0 || mText.compare(pos, 2, "||") == 0)
					return true;

				if (c != ' ' && c != '\t')
					return false;

				size_t next = mText.find_first_not_of(" \t", pos);
				return next != std::string::npos && (wordAt(next, "and") || wordAt(next, "or"));
			}

			std::shared_ptr<Condition> parseOr(std::string& error)
			{
				auto left = parseAnd(error);
				if (left == nullptr)
					return nullptr;

				while (takeOperator("||", "or"))
				{
					auto right = parseAnd(error);
					if (right == nullptr)
						return nullptr;

					left = std::make_shared<BinaryCondition>(false, left, right);
				}

				return left;
			}

			std::shared_ptr<Condition> parseAnd(std::string& error)
			{
				auto left = parseNot(error);
				if (left == nullptr)
					return nullptr;

				while (takeOperator("&&", "and"))
				{
					auto right = parseNot(error);
					if (right == nullptr)
						return nullptr;

					left = std::make_shared<BinaryCondition>(true, left, right);
				}

				return left;
			}

			std::shared_ptr<Condition> parseNot(std::string& error)
			{
				skipSpaces();
				if (mPos >= mText.size())
				{
					error = "expression ends too early";
					return nullptr;
				}

				if (mText[mPos] == '!' || wordAt(mPos, "not"))
				{
					mPos += mText[mPos] == '!' ? 1 : 3;
					auto inner = parseNot(error);
					if (inner == nullptr)
						return nullptr;

					return std::make_shared<NotCondition>(inner);
				}

				if (mText[mPos] == '(')
				{
					mPos++;
					auto inner = parseOr(error);
					if (inner == nullptr)
						return nullptr;

					skipSpaces();
					if (mPos >= mText.size() || mText[mPos] != ')')
					{
						error = "missing ')'";
						return nullptr;
					}

					mPos++;
					return inner;
				}

				return parseTest(error);
			}

			std::shared_ptr<Condition> parseTest(std::string& error)
			{
				size_t start = mPos;
				while (mPos < mText.size() && !testEndsAt(mPos))
					mPos++;

				std::string test = trim(mText.substr(start, mPos - start));
				if (test.empty())
				{
					error = "empty test";
					return nullptr;
				}

				if (test == "true") return std::make_shared<ConstCondition>(true);
				if (test == "false") return std::make_shared<ConstCondition>(false);

				size_t colon = test.find(':');
				if (colon == std::string::npos)
				{
					error = "'" + test + "' is not a test (expected kind:argument)";
					return nullptr;
				}

				std::string kind = test.substr(0, colon);
				std::string arg = trim(test.substr(colon + 1));

				static const std::vector<std::string> kinds = { "env", "exists", "conf", "setting", "value", "cmd", "builtin", "feature", "custom-feature", "global-feature", "system" };
				if (std::find(kinds.cbegin(), kinds.cend(), kind) == kinds.cend())
				{
					error = "unknown test '" + kind + ":'";
					return nullptr;
				}

				if (arg.empty())
				{
					error = "'" + kind + ":' needs an argument";
					return nullptr;
				}

				if (kind == "feature" && !MenuScope::isFeatureName(arg))
				{
					error = "unknown feature '" + arg + "'";
					return nullptr;
				}

				return std::make_shared<TestCondition>(kind, arg);
			}

			std::string mText;
			size_t mPos;
		};
	}

	std::shared_ptr<Condition> Condition::parse(const std::string& expression, std::string& error)
	{
		Parser parser(expression);
		return parser.parse(error);
	}

	bool evaluateCondition(const std::string& expression, const ConditionContext& ctx)
	{
		if (trim(expression).empty())
			return true;

		std::string error;
		auto condition = Condition::parse(expression, error);
		if (condition == nullptr)
		{
			LOG(LogError) << "Menus: bad condition '" << expression << "': " << error;
			return false;
		}

		return condition->eval(ctx);
	}

	bool isTruthy(const std::string& value)
	{
		std::string lower = Utils::String::toLower(trim(value));
		return lower == "1" || lower == "true" || lower == "on" || lower == "yes";
	}
}

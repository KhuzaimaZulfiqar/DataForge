#ifndef DATAFORGE_EXPRESSION_ENGINE_H
#define DATAFORGE_EXPRESSION_ENGINE_H

// =============================================================================
// Lab 8: Expression Engine (Infix -> Postfix & Prefix + Evaluator + What-If)
// Role in DataForge: Parses custom mathematical formulas referencing dataset
//                    columns (e.g., "(Price * ChangePct) / (Volatility + 1)" or
//                    "PM25 * 0.8 + NO2 * 0.2"), converts using ArrayStack and
//                    evaluates using LinkedStack.
// Time Complexity: O(L) for tokenization, conversion, and evaluation (L = tokens)
// =============================================================================

#include <string>
#include <cmath>
#include <cctype>
#include <stdexcept>
#include "DynamicArray.h"
#include "DataModels.h"
#include "Stack.h"

namespace dataforge {

struct VariableBinding {
    std::string name;
    double value;

    VariableBinding() : name(""), value(0.0) {}
    VariableBinding(const std::string& n, double v) : name(n), value(v) {}
};

class ExpressionEngine {
private:
    static int precedence(const std::string& op) {
        if (op == "+" || op == "-") return 1;
        if (op == "*" || op == "/") return 2;
        if (op == "^") return 3;
        return 0;
    }

    static bool isRightAssociative(const std::string& op) {
        return op == "^";
    }

    static bool isOperatorChar(char c) {
        return c == '+' || c == '-' || c == '*' || c == '/' || c == '^';
    }

    static double applyOperator(const std::string& op, double a, double b) {
        if (op == "+") return a + b;
        if (op == "-") return a - b;
        if (op == "*") return a * b;
        if (op == "/") {
            if (std::fabs(b) < 1e-12) return 0.0; // Safe division guard
            return a / b;
        }
        if (op == "^") return std::pow(a, b);
        throw std::runtime_error("Unknown operator: " + op);
    }

    static double resolveVariable(const std::string& name,
                                  const DynamicArray<VariableBinding>& vars) {
        std::string target = toLowerString(name);
        for (size_t i = 0; i < vars.size(); ++i) {
            if (toLowerString(vars[i].name) == target) {
                return vars[i].value;
            }
        }
        return 0.0;
    }

public:
    // Tokenize infix string into Numbers, Column Identifiers, Operators, Parens - O(N)
    static DynamicArray<Token> tokenize(const std::string& expr) {
        DynamicArray<Token> tokens;
        size_t i = 0;
        size_t n = expr.size();

        while (i < n) {
            char c = expr[i];
            if (std::isspace(static_cast<unsigned char>(c))) {
                ++i;
                continue;
            }

            // Handle unary minus (e.g., "-15" or "(-2 * Price)")
            bool isUnaryMinus = (c == '-') &&
                (tokens.empty() ||
                 tokens[tokens.size() - 1].type == TokenType::OPERATOR ||
                 tokens[tokens.size() - 1].type == TokenType::LEFT_PAREN);

            if (std::isdigit(static_cast<unsigned char>(c)) || c == '.' ||
                (isUnaryMinus && i + 1 < n &&
                 (std::isdigit(static_cast<unsigned char>(expr[i + 1])) || expr[i + 1] == '.'))) {
                size_t start = i;
                if (isUnaryMinus) ++i;
                bool hasDot = false;
                while (i < n && (std::isdigit(static_cast<unsigned char>(expr[i])) ||
                                 (expr[i] == '.' && !hasDot))) {
                    if (expr[i] == '.') hasDot = true;
                    ++i;
                }
                std::string numStr = expr.substr(start, i - start);
                double val = 0.0;
                tryParseDouble(numStr, val);
                tokens.pushBack(Token(TokenType::NUMBER, numStr, val));
                continue;
            }

            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                size_t start = i;
                while (i < n && (std::isalnum(static_cast<unsigned char>(expr[i])) || expr[i] == '_')) {
                    ++i;
                }
                std::string ident = expr.substr(start, i - start);
                tokens.pushBack(Token(TokenType::VARIABLE, ident, 0.0));
                continue;
            }

            if (c == '(') {
                tokens.pushBack(Token(TokenType::LEFT_PAREN, "("));
                ++i;
                continue;
            }
            if (c == ')') {
                tokens.pushBack(Token(TokenType::RIGHT_PAREN, ")"));
                ++i;
                continue;
            }
            if (isOperatorChar(c)) {
                tokens.pushBack(Token(TokenType::OPERATOR, std::string(1, c)));
                ++i;
                continue;
            }

            throw std::runtime_error(std::string("Unexpected character in expression: ") + c);
        }

        return tokens;
    }

    // Infix -> Postfix (Shunting-Yard using ArrayStack) - O(L)
    static DynamicArray<Token> infixToPostfix(const DynamicArray<Token>& infix) {
        DynamicArray<Token> output;
        ArrayStack<Token> opStack;

        for (size_t i = 0; i < infix.size(); ++i) {
            const Token& tok = infix[i];
            if (tok.type == TokenType::NUMBER || tok.type == TokenType::VARIABLE) {
                output.pushBack(tok);
            } else if (tok.type == TokenType::LEFT_PAREN) {
                opStack.push(tok);
            } else if (tok.type == TokenType::RIGHT_PAREN) {
                bool matched = false;
                while (!opStack.empty()) {
                    Token top = opStack.pop();
                    if (top.type == TokenType::LEFT_PAREN) {
                        matched = true;
                        break;
                    }
                    output.pushBack(top);
                }
                if (!matched) {
                    throw std::runtime_error("Mismatched parentheses in expression");
                }
            } else if (tok.type == TokenType::OPERATOR) {
                while (!opStack.empty() && opStack.peek().type == TokenType::OPERATOR) {
                    const std::string& topOp = opStack.peek().text;
                    int pTop = precedence(topOp);
                    int pCur = precedence(tok.text);
                    if ((!isRightAssociative(tok.text) && pTop >= pCur) ||
                        (isRightAssociative(tok.text) && pTop > pCur)) {
                        output.pushBack(opStack.pop());
                    } else {
                        break;
                    }
                }
                opStack.push(tok);
            }
        }

        while (!opStack.empty()) {
            Token top = opStack.pop();
            if (top.type == TokenType::LEFT_PAREN || top.type == TokenType::RIGHT_PAREN) {
                throw std::runtime_error("Mismatched parentheses in expression");
            }
            output.pushBack(top);
        }
        return output;
    }

    // Infix -> Prefix (Reverse -> Swap parens -> Shunting-Yard -> Reverse) - O(L)
    static DynamicArray<Token> infixToPrefix(const DynamicArray<Token>& infix) {
        DynamicArray<Token> reversed;
        for (size_t i = infix.size(); i > 0; --i) {
            Token tok = infix[i - 1];
            if (tok.type == TokenType::LEFT_PAREN) {
                tok.type = TokenType::RIGHT_PAREN;
                tok.text = ")";
            } else if (tok.type == TokenType::RIGHT_PAREN) {
                tok.type = TokenType::LEFT_PAREN;
                tok.text = "(";
            }
            reversed.pushBack(tok);
        }

        DynamicArray<Token> output;
        ArrayStack<Token> opStack;
        for (size_t i = 0; i < reversed.size(); ++i) {
            const Token& tok = reversed[i];
            if (tok.type == TokenType::NUMBER || tok.type == TokenType::VARIABLE) {
                output.pushBack(tok);
            } else if (tok.type == TokenType::LEFT_PAREN) {
                opStack.push(tok);
            } else if (tok.type == TokenType::RIGHT_PAREN) {
                while (!opStack.empty() && opStack.peek().type != TokenType::LEFT_PAREN) {
                    output.pushBack(opStack.pop());
                }
                if (!opStack.empty()) opStack.pop();
            } else if (tok.type == TokenType::OPERATOR) {
                while (!opStack.empty() && opStack.peek().type == TokenType::OPERATOR) {
                    int pTop = precedence(opStack.peek().text);
                    int pCur = precedence(tok.text);
                    if ((isRightAssociative(tok.text) && pTop >= pCur) ||
                        (!isRightAssociative(tok.text) && pTop > pCur)) {
                        output.pushBack(opStack.pop());
                    } else {
                        break;
                    }
                }
                opStack.push(tok);
            }
        }
        while (!opStack.empty()) {
            output.pushBack(opStack.pop());
        }

        DynamicArray<Token> prefix;
        for (size_t i = output.size(); i > 0; --i) {
            prefix.pushBack(output[i - 1]);
        }
        return prefix;
    }

    // Evaluate Postfix expression using LinkedStack - O(L)
    static double evaluatePostfix(const DynamicArray<Token>& postfix,
                                  const DynamicArray<VariableBinding>& vars) {
        LinkedStack<double> valStack;
        for (size_t i = 0; i < postfix.size(); ++i) {
            const Token& tok = postfix[i];
            if (tok.type == TokenType::NUMBER) {
                valStack.push(tok.numericValue);
            } else if (tok.type == TokenType::VARIABLE) {
                valStack.push(resolveVariable(tok.text, vars));
            } else if (tok.type == TokenType::OPERATOR) {
                if (valStack.size() < 2) {
                    throw std::runtime_error("Invalid postfix expression: insufficient operands");
                }
                double b = valStack.pop();
                double a = valStack.pop();
                valStack.push(applyOperator(tok.text, a, b));
            }
        }
        if (valStack.size() != 1) {
            throw std::runtime_error("Invalid postfix expression: malformed stack state");
        }
        return valStack.pop();
    }

    // Evaluate Prefix expression (right-to-left scan using LinkedStack) - O(L)
    static double evaluatePrefix(const DynamicArray<Token>& prefix,
                                 const DynamicArray<VariableBinding>& vars) {
        LinkedStack<double> valStack;
        for (size_t i = prefix.size(); i > 0; --i) {
            const Token& tok = prefix[i - 1];
            if (tok.type == TokenType::NUMBER) {
                valStack.push(tok.numericValue);
            } else if (tok.type == TokenType::VARIABLE) {
                valStack.push(resolveVariable(tok.text, vars));
            } else if (tok.type == TokenType::OPERATOR) {
                if (valStack.size() < 2) {
                    throw std::runtime_error("Invalid prefix expression: insufficient operands");
                }
                double a = valStack.pop();
                double b = valStack.pop();
                valStack.push(applyOperator(tok.text, a, b));
            }
        }
        if (valStack.size() != 1) {
            throw std::runtime_error("Invalid prefix expression: malformed stack state");
        }
        return valStack.pop();
    }

    static std::string tokensToString(const DynamicArray<Token>& tokens) {
        std::string out;
        for (size_t i = 0; i < tokens.size(); ++i) {
            if (i > 0) out += " ";
            out += tokens[i].text;
        }
        return out;
    }
};

} // namespace dataforge

#endif // DATAFORGE_EXPRESSION_ENGINE_H


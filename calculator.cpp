#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include <stack>
#include <map>
#include <cctype>
#include <sstream>
#include <algorithm>
#include <cmath>

// Для поддержки русского языка в консоли Windows
#ifdef _WIN32
#include <windows.h>
#endif

// Перечисление типов токенов
enum TokenTypes
{
    TOKEN_NUMBER,              // Число
    TOKEN_TEXT,                // Текст (слово/буква)
    TOKEN_OPERATOR,            // Оператор
    TOKEN_OPENING_PARENTHESIS, // Открывающая скобка
    TOKEN_CLOSING_PARENTHESIS, // Закрывающая скобка
    TOKEN_COMMA,               // Запятая
    TOKEN_FUNCTION             // Функция
};

// Класс токена
class Token
{
private:
    int type;
    std::string text;
    int index;

public:
    // Конструктор
    Token(int tokenType, const std::string& tokenText, int tokenIndex)
        : type(tokenType), text(tokenText), index(tokenIndex)
    {
    }

    // Конструктор копирования
    Token(const Token& other)
        : type(other.type), text(other.text), index(other.index)
    {
    }

    // Оператор присваивания
    Token& operator=(const Token& other)
    {
        if (this != &other)
        {
            type = other.type;
            text = other.text;
            index = other.index;
        }
        return *this;
    }

    // Деструктор
    ~Token() {}

    // Геттеры
    int getType() const { return type; }
    std::string getText() const { return text; }
    int getIndex() const { return index; }
};

// Класс оператора
class Operator
{
private:
    std::string symbol;
    int priority;
    bool rightAssociative;

public:
    Operator(const std::string& sym, int prio, bool rightAssoc)
        : symbol(sym), priority(prio), rightAssociative(rightAssoc)
    {
    }

    Operator(const Operator& other)
        : symbol(other.symbol), priority(other.priority), rightAssociative(other.rightAssociative)
    {
    }

    ~Operator() {}

    std::string getSymbol() const { return symbol; }
    int getPriority() const { return priority; }
    bool isRightAssociative() const { return rightAssociative; }
};

// Класс для парсинга и вычисления выражений
class ExpressionCalculator
{
private:
    // Операторы
    static std::map<std::string, Operator*> operators;

    // Преобразование int в string
    static std::string toString(int value)
    {
        char buffer[32];
        //sprintf_s(buffer, sizeof(buffer), "%d", value);
        sprintf(buffer, "%d", value);
        return std::string(buffer);
    }

    // Преобразование double в string
    static std::string toString(double value)
    {
        char buffer[64];
        //sprintf_s(buffer, sizeof(buffer), "%g", value);
        sprintf(buffer, "%g", value);
        return std::string(buffer);
    }

    // Очистка стека токенов
    static void clearStack(std::stack<Token*>& stack)
    {
        while (!stack.empty())
        {
            stack.pop();
        }
    }

    // Преобразование строки в число
    static double parseNumber(const std::string& text, int index, std::string& error)
    {
        char* endptr;
        double val = strtod(text.c_str(), &endptr);

        if (*endptr != '\0')
        {
            error = "Невозможно распарсить число '" + text + "' в позиции " + toString(index);
            return 0;
        }
        return val;
    }

public:
    // Инициализация операторов
    static void initializeOperators()
    {
        if (operators.empty())
        {
            operators["+"] = new Operator("+", 2, false);
            operators["-"] = new Operator("-", 2, false);
            operators["*"] = new Operator("*", 3, false);
            operators["/"] = new Operator("/", 3, false);
            operators["u-"] = new Operator("u-", 4, true);
        }
    }

    // Очистка операторов
    static void cleanupOperators()
    {
        for (std::map<std::string, Operator*>::iterator it = operators.begin();
            it != operators.end(); ++it)
        {
            delete it->second;
        }
        operators.clear();
    }

    // Очистка вектора токенов
    static void clearTokens(std::vector<Token*>& tokens)
    {
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            delete tokens[i];
        }
        tokens.clear();
    }

    // Разбивка на токены
    static bool tokenize(const std::string& inputString,
        std::vector<Token*>& tokens,
        std::string& error)
    {
        int i = 0;

        while (i < (int)inputString.length())
        {
            char charI = inputString[i];

            // Пропускаем пробелы
            if (isspace(charI))
            {
                i++;
                continue;
            }

            // Если цифра или точка - число
            if (isdigit(charI) || charI == '.')
            {
                int startPosition = i;
                bool findDot = false;
                bool hasDigit = false;

                while (i < (int)inputString.length() &&
                    (isdigit(inputString[i]) ||
                        (!findDot && inputString[i] == '.')))
                {
                    if (inputString[i] == '.')
                    {
                        if (findDot)
                        {
                            error = "Неверный формат числа в позиции " + toString(startPosition) + ": несколько точек в числе";
                            return false;
                        }
                        findDot = true;
                    }
                    else
                    {
                        hasDigit = true;
                    }
                    i++;
                }

                std::string numText = inputString.substr(startPosition, i - startPosition);

                if (numText == "." || !hasDigit)
                {
                    error = "Неверный формат числа в позиции " + toString(startPosition) +
                        ": '" + numText + "'";
                    return false;
                }

                tokens.push_back(new Token(TOKEN_NUMBER, numText, startPosition));
                continue;
            }

            // Если буква - текст (идентификатор)
            if (isalpha(charI))
            {
                int start = i;
                i++;
                while (i < (int)inputString.length() && isalpha(inputString[i]))
                {
                    i++;
                }

                std::string text = inputString.substr(start, i - start);
                tokens.push_back(new Token(TOKEN_TEXT, text, start));
                continue;
            }

            // Обработка операторов и скобок
            switch (charI)
            {
            case '+':
            case '-':
            case '*':
            case '/':
                tokens.push_back(new Token(TOKEN_OPERATOR, std::string(1, charI), i));
                i++;
                break;
            case '(':
                tokens.push_back(new Token(TOKEN_OPENING_PARENTHESIS, "(", i));
                i++;
                break;
            case ')':
                tokens.push_back(new Token(TOKEN_CLOSING_PARENTHESIS, ")", i));
                i++;
                break;
            case ',':
                tokens.push_back(new Token(TOKEN_COMMA, ",", i));
                i++;
                break;
            default:
                error = "Неизвестный символ '" + std::string(1, charI) +
                    "' в позиции " + toString(i);
                return false;
            }
        }

        error = "";
        return true;
    }

    // АЛГОРИТМ СОРТИРОВОЧНОЙ СТАНЦИИ
    static bool shuntingYard(std::vector<Token*>& tokens,
        std::vector<Token*>& outputRpn,
        std::string& error)
    {
        std::stack<Token*> operatorStack;

        for (int t = 0; t < (int)tokens.size(); t++)
        {
            Token* token = tokens[t];

            // Число - сразу в выход
            if (token->getType() == TOKEN_NUMBER)
            {
                outputRpn.push_back(token);
                continue;
            }

            // Функция: текст + открывающая скобка
            if (token->getType() == TOKEN_TEXT &&
                t + 1 < (int)tokens.size() &&
                tokens[t + 1]->getType() == TOKEN_OPENING_PARENTHESIS)
            {
                std::string funcName = token->getText();
                if (funcName != "log")
                {
                    error = "Неизвестная функция '" + funcName + "' в позиции " +
                        toString(token->getIndex());
                    return false;
                }

                operatorStack.push(new Token(TOKEN_FUNCTION, funcName, token->getIndex()));
                continue;
            }

            // Текст (не функция) - ошибка
            if (token->getType() == TOKEN_TEXT)
            {
                error = "Неизвестный идентификатор '" + token->getText() +
                    "' в позиции " + toString(token->getIndex());
                return false;
            }

            // Оператор
            if (token->getType() == TOKEN_OPERATOR)
            {
                std::string opSymbol = token->getText();
                bool isUnary = false;

                // Распознавание унарного минуса
                if (opSymbol == "-")
                {
                    if (t == 0)
                    {
                        isUnary = true;
                    }
                    else
                    {
                        Token* prevTok = tokens[t - 1];
                        int prevType = prevTok->getType();

                        if (prevType == TOKEN_OPERATOR ||
                            prevType == TOKEN_OPENING_PARENTHESIS ||
                            prevType == TOKEN_COMMA)
                        {
                            isUnary = true;
                        }
                    }
                }

                if (isUnary)
                {
                    opSymbol = "u-";
                }

                // Проверяем существование оператора
                std::map<std::string, Operator*>::iterator it = operators.find(opSymbol);
                if (it == operators.end())
                {
                    error = "Неизвестный оператор '" + opSymbol + "' в позиции " +
                        toString(token->getIndex());
                    return false;
                }

                Operator* op1 = it->second;

                // Выталкиваем операции с большим или равным приоритетом
                while (!operatorStack.empty())
                {
                    Token* topOp = operatorStack.top();

                    if (topOp->getType() == TOKEN_OPERATOR)
                    {
                        std::string topOpText = topOp->getText();

                        std::map<std::string, Operator*>::iterator it2 = operators.find(topOpText);
                        if (it2 == operators.end())
                        {
                            error = "Неизвестный оператор в стеке: " + topOpText;
                            return false;
                        }

                        Operator* op2 = it2->second;

                        if ((!op1->isRightAssociative() && op1->getPriority() <= op2->getPriority()) ||
                            (op1->isRightAssociative() && op1->getPriority() < op2->getPriority()))
                        {
                            outputRpn.push_back(topOp);
                            operatorStack.pop();
                        }
                        else
                        {
                            break;
                        }
                    }
                    else if (topOp->getType() == TOKEN_FUNCTION)
                    {
                        outputRpn.push_back(topOp);
                        operatorStack.pop();
                    }
                    else
                    {
                        break;
                    }
                }

                // ИСПРАВЛЕНИЕ: для унарного минуса создаём новый токен
                if (isUnary)
                {
                    Token* unaryToken = new Token(TOKEN_OPERATOR, "u-", token->getIndex());
                    operatorStack.push(unaryToken);
                }
                else
                {
                    operatorStack.push(token);
                }
                continue;
            }

            // Открывающая скобка - в стек
            if (token->getType() == TOKEN_OPENING_PARENTHESIS)
            {
                operatorStack.push(token);
                continue;
            }

            // Закрывающая скобка - выталкиваем до открывающей
            if (token->getType() == TOKEN_CLOSING_PARENTHESIS)
            {
                bool foundOpeningParenthesis = false;

                while (!operatorStack.empty())
                {
                    Token* topOp = operatorStack.top();
                    operatorStack.pop();

                    if (topOp->getType() == TOKEN_OPENING_PARENTHESIS)
                    {
                        foundOpeningParenthesis = true;
                        break;
                    }
                    else
                    {
                        outputRpn.push_back(topOp);
                    }
                }

                if (!foundOpeningParenthesis)
                {
                    error = "Несоответствие скобок - закрывающая без открывающей в позиции " +
                        toString(token->getIndex());
                    return false;
                }
                continue;
            }

            // Запятая - разделитель аргументов функции
            if (token->getType() == TOKEN_COMMA)
            {
                bool foundOpeningParenthesis = false;

                while (!operatorStack.empty())
                {
                    Token* topOp = operatorStack.top();
                    if (topOp->getType() == TOKEN_OPENING_PARENTHESIS)
                    {
                        foundOpeningParenthesis = true;
                        break;
                    }
                    outputRpn.push_back(topOp);
                    operatorStack.pop();
                }

                if (!foundOpeningParenthesis)
                {
                    error = "Запятая вне скобок в позиции " +
                        toString(token->getIndex());
                    return false;
                }
                continue;
            }
        }

        // Выталкиваем оставшиеся операторы
        while (!operatorStack.empty())
        {
            Token* topOp = operatorStack.top();
            operatorStack.pop();

            if (topOp->getType() == TOKEN_OPENING_PARENTHESIS)
            {
                error = "Несоответствие скобок - незакрытая открывающая скобка";
                return false;
            }
            outputRpn.push_back(topOp);
        }

        return true;
    }

    // Вычисление логарифма
    static double calculateLog(double a, double b, std::string& error)
    {
        if (a <= 0 || b <= 0 || b == 1)
        {
            error = "Некорректные аргументы для log";
            return 0;
        }
        return log(a) / log(b);
    }

    // Вычисление выражения по ОПН
    static bool evaluateRPN(std::vector<Token*>& rpn,
        double& result,
        std::string& error)
    {
        std::stack<double> evalStack;

        for (size_t i = 0; i < rpn.size(); i++)
        {
            Token* token = rpn[i];

            if (token->getType() == TOKEN_NUMBER)
            {
                double val = parseNumber(token->getText(), token->getIndex(), error);
                if (!error.empty()) return false;
                evalStack.push(val);
                continue;
            }

            if (token->getType() == TOKEN_OPERATOR)
            {
                if (token->getText() == "u-")
                {
                    if (evalStack.size() < 1)
                    {
                        error = "Недостаточно операндов для унарного минуса";
                        return false;
                    }
                    double a = evalStack.top(); evalStack.pop();
                    evalStack.push(-a);
                }
                else
                {
                    if (evalStack.size() < 2)
                    {
                        error = "Недостаточно операндов для оператора '" + token->getText() + "'";
                        return false;
                    }

                    double b = evalStack.top(); evalStack.pop();
                    double a = evalStack.top(); evalStack.pop();

                    if (token->getText() == "+")
                        evalStack.push(a + b);
                    else if (token->getText() == "-")
                        evalStack.push(a - b);
                    else if (token->getText() == "*")
                        evalStack.push(a * b);
                    else if (token->getText() == "/")
                    {
                        if (b == 0.0)
                        {
                            error = "Деление на ноль";
                            return false;
                        }
                        evalStack.push(a / b);
                    }
                }
                continue;
            }

            if (token->getType() == TOKEN_FUNCTION)
            {
                if (evalStack.size() < 2)
                {
                    error = "Недостаточно аргументов для функции '" + token->getText() + "'";
                    return false;
                }

                double arg2 = evalStack.top(); evalStack.pop();
                double arg1 = evalStack.top(); evalStack.pop();

                if (token->getText() == "log")
                {
                    double res = calculateLog(arg1, arg2, error);
                    if (!error.empty()) return false;
                    evalStack.push(res);
                }
                continue;
            }
        }

        if (evalStack.size() != 1)
        {
            error = "Некорректное выражение: в стеке осталось " +
                toString((int)evalStack.size()) + " элементов";
            return false;
        }

        result = evalStack.top();
        return true;
    }

    // Главный метод - вычисление выражения
    static bool calculate(const std::string& inputString,
        double& result,
        std::string& error,
        bool printRpn = false)
    {
        std::vector<Token*> tokens;
        std::vector<Token*> rpn;

        if (!tokenize(inputString, tokens, error))
        {
            clearTokens(tokens);
            return false;
        }

        if (!shuntingYard(tokens, rpn, error))
        {
            for (size_t i = 0; i < rpn.size(); i++)
            {
                bool isOriginal = false;
                for (size_t j = 0; j < tokens.size(); j++)
                {
                    if (rpn[i] == tokens[j])
                    {
                        isOriginal = true;
                        break;
                    }
                }
                if (!isOriginal) delete rpn[i];
            }
            clearTokens(tokens);
            return false;
        }

        if (printRpn)
        {
            std::cout << "ОПН: ";
            for (size_t i = 0; i < rpn.size(); i++)
            {
                std::cout << rpn[i]->getText() << " ";
            }
            std::cout << std::endl;
        }

        if (!evaluateRPN(rpn, result, error))
        {
            for (size_t i = 0; i < rpn.size(); i++)
            {
                bool isOriginal = false;
                for (size_t j = 0; j < tokens.size(); j++)
                {
                    if (rpn[i] == tokens[j])
                    {
                        isOriginal = true;
                        break;
                    }
                }
                if (!isOriginal) delete rpn[i];
            }
            clearTokens(tokens);
            return false;
        }

        for (size_t i = 0; i < rpn.size(); i++)
        {
            bool isOriginal = false;
            for (size_t j = 0; j < tokens.size(); j++)
            {
                if (rpn[i] == tokens[j])
                {
                    isOriginal = true;
                    break;
                }
            }
            if (!isOriginal) delete rpn[i];
        }

        clearTokens(tokens);
        return true;
    }
};

// Инициализация статических членов
std::map<std::string, Operator*> ExpressionCalculator::operators;

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
#endif

    ExpressionCalculator::initializeOperators();
    bool printRpn = true;

    std::cout << "ПРОГРАММА-КАЛЬКУЛЯТОР" << std::endl;
    std::cout << "=================================" << std::endl;
    std::cout << "Поддерживаются:" << std::endl;
    std::cout << "  - Числа: 1, 223, 4.2, 34., .86" << std::endl;
    std::cout << "  - Операторы: +, -, *, /" << std::endl;
    std::cout << "  - Унарный минус: -5" << std::endl;
    std::cout << "  - Скобки: ( )" << std::endl;
    std::cout << "  - Функция: log(a, b)" << std::endl;
    std::cout << "Для выхода нажмите Enter при пустой строке" << std::endl;
    std::cout << "--------------------------" << std::endl;

    while (true)
    {
        std::cout << "Введите выражение: ";
        std::string inputString;
        std::getline(std::cin, inputString);

        if (inputString.empty()) break;

        double result = 0;
        std::string error;

        if (ExpressionCalculator::calculate(inputString, result, error, printRpn))
        {
            std::cout << "\nРЕЗУЛЬТАТ: " << result << std::endl;
        }
        else
        {
            std::cout << "\nОШИБКА: " << error << std::endl;
        }
        std::cout << std::endl;
    }

    ExpressionCalculator::cleanupOperators();
    std::cout << "Программа завершена." << std::endl;
    return 0;
}

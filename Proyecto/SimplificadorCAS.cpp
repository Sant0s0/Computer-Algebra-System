/*
Autores: Manuela Alejandra Trujillo, Mariana García Marín y Santiago Osorio Quiroga.

Este proyecto fue desarrollado con el propósito de estudiar y comprender los algoritmos heurísticos empleados en los 
Sistemas de Álgebra Computacional (Computer Algebra Systems, CAS). En particular, se enfoca en el análisis de técnicas de 
\simplificación simbólica basadas en algoritmos recursivos de tipo bottom-up y en el uso de Árboles de Sintaxis Abstracta 
(Abstract Syntax Trees, AST) como estructura fundamental para la representación y manipulación de expresiones matemáticas.

La implementación del sistema requirió la integración de conceptos provenientes de diversas áreas de las ciencias de la computación 
y las matemáticas. Entre ellas se encuentran la teoría de grafos, utilizada para modelar y recorrer estructuras jerárquicas de expresiones; 
la teoría de compiladores, necesaria para el análisis, representación y transformación de expresiones simbólicas; y el diseño de algoritmos 
heurísticos orientados a la búsqueda de formas equivalentes más simples o más convenientes de una expresión matemática.

El objetivo principal del proyecto es proporcionar una aproximación práctica a los mecanismos internos que emplean los sistemas de 
álgebra computacional modernos para transformar expresiones complejas en representaciones más compactas, legibles y eficientes, preservando 
en todo momento su equivalencia matemática. De esta manera, el código sirve tanto como herramienta educativa para la comprensión de técnicas 
de simplificación simbólica como plataforma experimental para el estudio de estrategias heurísticas aplicadas al álgebra computacional.
*/

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

using namespace std;

// PARTE 1, Analizador lexicografico, define si una expresion es valida o no.
// Se definen los tipos de token para el analizador lexicografico
enum class TokenType{
    NUMBER,
    IDENTIFIER,
    PLUS,
    MINUS,
    MUL,
    DIV,
    POW,
    LPAREN,
    RPAREN,
    END
};

// Se crea la estructura token, que alberga el tipo y el texto especifico,
// ejemplo 1234 tiene tipo NUMBER y text "1234"
struct Token{
    TokenType type;
    string text;
};

// Se crea el tokenizer, esto es lo que crea mis tokens que despues pasare
// a mi parser que convierte los tokens en un arbol
class Tokenizer{
public:

    vector<Token> tokenize(const string& input){
        vector<Token> tokens;
        int i = 0;

        while(i < input.size()){
            char c = input[i];

            if(isspace(c)){
                i++;
            }

            // si es espacio se salta
            else if(c == '+'){
                // operadores
                tokens.push_back({TokenType::PLUS, "+"});
                i++;
            }

            else if(c == '-'){
                tokens.push_back({TokenType::MINUS, "-"});
                i++;
            }

            else if(c == '*'){
                tokens.push_back({TokenType::MUL, "*"});
                i++;
            }

            else if(c == '/'){
                tokens.push_back({TokenType::DIV, "/"});
                i++;
            }

            else if(c == '^'){
                tokens.push_back({TokenType::POW, "^"});
                i++;
            }

            else if(c == '('){
                tokens.push_back({TokenType::LPAREN, "("});
                i++;
            }

            else if(c == ')'){
                tokens.push_back({TokenType::RPAREN, ")"});
                i++;
            }

            else if(isdigit(c)){
                // todo el numero
                string number;

                while(i < input.size() && isdigit(input[i])){
                    number += input[i];
                    i++; // avanza hasta despues que termina el numero
                }

                tokens.push_back({TokenType::NUMBER, number});
            }

            else if(isalpha(c)){
                string identifier;

                while(i < input.size() && isalnum(input[i])){
                    identifier += input[i];
                    i++;
                }

                tokens.push_back({TokenType::IDENTIFIER, identifier});
            }

            else{
                throw std::runtime_error("token invalido, expresion matematica no valida");
            }
        }

        tokens.push_back({TokenType::END, ""});
        return tokens;
    }
};

// Tenemos la clase base Expr, cada parte de la expresion es su propia expresion y heredara los metodos de esta clase base
class Expr{
public:

    virtual ~Expr() = default;
    virtual string toString() const = 0;
};

// Esto crea las expresiones que son numeros
class NumberExpr : public Expr{
public:

    int value;

    // mala practica porque esta en public pero es bueno para no tener
    // funciones de más como callValue o algo parecido
    NumberExpr(int value){
        this->value = value;
    }

    string toString() const override{
        return to_string(value);
    }
};

// Esto crea las expresiones que son variables
class VariableExpr : public Expr{
public:

    string name;

    VariableExpr(const string& name){
        this->name = name;
    }

    string toString() const override{
        return name;
    }
};

// Esto crea las expresiones que son sumas,
// por ejemplo 1+2+3, esto crearia un arbol n-ario
// que se puede representar como add(1,2,3)
class AddExpr : public Expr{
public:

    vector<Expr*> terms;

    AddExpr(const vector<Expr*>& terms){
        this->terms = terms;
    }

    string toString() const override{
        string result = "(";

        for(int i = 0; i < terms.size(); i++){
            result += terms[i]->toString();

            if(i + 1 < terms.size()){
                result += "+";
            }
        }

        result += ")";
        return result;
    }
};

// Esto crea las expresiones que son multiplicaciones
// a traves de un arbol n-ario que se puede representar
// como MulExpr(x,y,z) podemos hacer esto porque
// la multiplicacion y suma son conmutativas
class MulExpr : public Expr{
public:

    vector<Expr*> factors;

    MulExpr(const vector<Expr*>& factors){
        this->factors = factors;
    }

    string toString() const override{
        string result = "(";

        for(int i = 0; i < factors.size(); i++){
            result += factors[i]->toString();

            if(i + 1 < factors.size()){
                result += "*";
            }
        }

        result += ")";
        return result;
    }
};

// Esto crea las expresiones que son potencias
class PowExpr : public Expr{
public:

    Expr* base;
    Expr* exponent;

    PowExpr(Expr* base, Expr* exponent){
        this->base = base;
        this->exponent = exponent;
    }

    string toString() const override{
        return "(" + base->toString() + "^" + exponent->toString() + ")";
    }
};

// Este es el parser, lo que esto hace es que convierte
// todos los tokens en un arbol de sintaxis abstracta
class Parser{
private:

    vector<Token> tokens;
    int pos = 0;

public:

    // le paso a mi vector tokens los tokens que me de mi tokenizer
    Parser(const vector<Token>& tokens){
        this->tokens = tokens;
    }

    // de esta forma llamo solo una funcion que parsea todo
    Expr* parse(){
        return parseExpression();
    }

private:

    // el usuario no necesita saber nada de esto

    // el token actual por el que voy
    Token current(){
        return tokens[pos];
    }

    // necesito saber cual tipo de token es el actual
    // en el que estoy
    bool match(TokenType type){
        if(current().type == type){
            pos++;
            return true;
        }

        return false;
    }

    // esta es la funcion que busca todos los terminos,
    // primero veo si el actual es termino (suma)
    // y si lo es voy a agregar este y los siguientes
    // a un nodo suma (add(x,y,z))
    Expr* parseExpression(){
        vector<Expr*> terms;

        terms.push_back(parseTerm());

        while(current().type == TokenType::PLUS){
            pos++;
            terms.push_back(parseTerm());
        }

        if(terms.size() == 1){
            return terms[0];
        }

        return new AddExpr(terms);
    }

    // esta funcion toma los factores de multiplicacion
    // y los parsea para que queden como un grupo
    // MulExpr{1,2,3,4}
    Expr* parseTerm(){
        vector<Expr*> factors;

        factors.push_back(parsePower());

        while(current().type == TokenType::MUL){
            pos++;
            factors.push_back(parsePower());
        }

        if(factors.size() == 1){
            return factors[0];
        }

        return new MulExpr(factors);
    }

    // esta funcion hace parsing de las potencias,
    // lo que hace es que cuando lee un ^
    // toma todas las cosas de la izquierda
    // y las deja en la parte de abajo,
    // y luego el exponente en la parte de arriba
    Expr* parsePower(){
        Expr* left = parseFactor();

        while(match(TokenType::POW)){
            Expr* right = parseFactor();
            left = new PowExpr(left, right);
        }

        return left;
    }

    // este toma todos los tokens,
    // lo que hace es que evalua que tipo de token es
    // y dependiendo de esto le hace el parsing
    Expr* parseFactor(){
        Token token = current();

        // numero
        if(match(TokenType::NUMBER)){
            return new NumberExpr(std::stoi(token.text));
        }

        // identificador
        if(match(TokenType::IDENTIFIER)){
            return new VariableExpr(token.text);
        }

        // expresion
        if(match(TokenType::LPAREN)){
            Expr* expr = parseExpression();
            match(TokenType::RPAREN);
            return expr;
        }

        return nullptr;
    }
};

// Lo que esto hace es verificar igualdades matematicas,
// es decir, verificar si x+y es lo mismo que y+x
bool equals(Expr* a, Expr* b){

    NumberExpr* numA = dynamic_cast<NumberExpr*>(a);
    NumberExpr* numB = dynamic_cast<NumberExpr*>(b);

    // toma los dos numeros y revisa el valor de estos
    if(numA && numB){
        return numA->value == numB->value;
    }

    VariableExpr* varA = dynamic_cast<VariableExpr*>(a);
    VariableExpr* varB = dynamic_cast<VariableExpr*>(b);

    // toma las dos variables y revisa si son la misma
    if(varA && varB){
        return varA->name == varB->name;
    }

    AddExpr* addA = dynamic_cast<AddExpr*>(a);
    AddExpr* addB = dynamic_cast<AddExpr*>(b);

    // si es una suma entonces entrar a esta condicion
    if(addA && addB){

        if(addA->terms.size() != addB->terms.size()){
            return false;
        }

        for(int i = 0; i < addA->terms.size(); i++){
            if(!equals(addA->terms[i], addB->terms[i])){
                return false;
            }
        }

        return true;
    }

    MulExpr* mulA = dynamic_cast<MulExpr*>(a);
    MulExpr* mulB = dynamic_cast<MulExpr*>(b);

    // para esto sucede lo mismo que la suma
    if(mulA && mulB){

        if(mulA->factors.size() != mulB->factors.size()){
            return false;
        }

        for(int i = 0; i < mulA->factors.size(); i++){
            if(!equals(mulA->factors[i], mulB->factors[i])){
                return false;
            }
        }

        return true;
    }

    PowExpr* powA = dynamic_cast<PowExpr*>(a);
    PowExpr* powB = dynamic_cast<PowExpr*>(b);

    // si las dos expresiones son una potencia
    if(powA && powB){
        return equals(powA->base, powB->base)
            && equals(powA->exponent, powB->exponent);
    }

    return false;
}

// Esto extrae los coeficientes,
// esto es super valioso para expresiones como 2x*3x
bool extractCoefficient(Expr* expr, int& coeff, Expr*& term){

    MulExpr* mul = dynamic_cast<MulExpr*>(expr);

    // tomo la expresion y la convierto en MulExpr
    if(mul){

        if(mul->factors.size() >= 2){

            NumberExpr* leftNum =
                dynamic_cast<NumberExpr*>(mul->factors[0]);

            // tomo el primer factor ya que este seria el coeficiente
            if(leftNum){

                coeff = leftNum->value;

                // tomo el segundo factor
                if(mul->factors.size() == 2){
                    term = mul->factors[1];
                }

                else{
                    vector<Expr*> remaining;

                    for(int i = 1; i < mul->factors.size(); i++){
                        remaining.push_back(mul->factors[i]);
                    }

                    term = new MulExpr(remaining);
                }

                return true;
            }
        }
    }

    // si no hay ningun coeficiente
    coeff = 1;
    term = expr;

    return true;
}

// Esta clasesota de aqui es lo que realmente
// aplica las reglas algebraicas del proyecto
// para simplificar expresiones matematicas
class Simplifier{
public:

    // Funcion principal de simplificacion
    // recibe una expresion y devuelve una version simplificada
    Expr* simplify(Expr* expr){

        // Si la expresion es solamente un numero
        // entonces ya esta simplificada
        if(dynamic_cast<NumberExpr*>(expr)){
            return expr;
        }

        // Si la expresion es solamente una variable
        // entonces tambien ya esta simplificada
        if(dynamic_cast<VariableExpr*>(expr)){
            return expr;
        }

        // Intentamos convertir la expresion a potencia
        PowExpr* pow = dynamic_cast<PowExpr*>(expr);

        // Si efectivamente era una potencia
        if(pow){

            // Simplificamos la base
            pow->base = simplify(pow->base);

            // Simplificamos el exponente
            pow->exponent = simplify(pow->exponent);

            // Retornamos la potencia simplificada
            return expr;
        }

        // Intentamos convertir la expresion a multiplicacion
        MulExpr* mul = dynamic_cast<MulExpr*>(expr);

        // Si la expresion era una multiplicacion
        if(mul){

            // Recorremos todos los factores
            // y simplificamos cada uno recursivamente
            for(int i = 0; i < mul->factors.size(); i++){
                mul->factors[i] = simplify(mul->factors[i]);
            }

            // Aqui guardaremos el producto de todos
            // los coeficientes numericos
            int product = 1;

            // Aqui guardaremos los factores que no son numeros
            vector<Expr*> newFactors;

            // Recorremos todos los factores
            for(Expr* factor : mul->factors){

                // Intentamos convertir el factor a numero
                NumberExpr* num =
                    dynamic_cast<NumberExpr*>(factor);

                // Si era un numero
                if(num){

                    // Multiplicamos el acumulador
                    product *= num->value;
                }

                // Si NO era un numero
                else{

                    // Lo dejamos como factor normal
                    newFactors.push_back(factor);
                }
            }

            // Si algun factor era 0
            // entonces toda la multiplicacion vale 0
            if(product == 0){
                return new NumberExpr(0);
            }

            // Si el producto es distinto de 1
            // agregamos el coeficiente al inicio
            if(product != 1){

                newFactors.insert( newFactors.begin(), new NumberExpr(product) );
            }

            // Si no quedaron factores
            // significa que todo eran numeros
            if(newFactors.size() == 0){
                return new NumberExpr(product);
            }

            // Si solo quedo un factor
            // entonces no necesitamos un nodo de multiplicacion
            if(newFactors.size() == 1){
                return newFactors[0];
            }

            // Retornamos una nueva multiplicacion simplificada
            return new MulExpr(newFactors);
        }

        // Intentamos convertir la expresion a suma
        AddExpr* add = dynamic_cast<AddExpr*>(expr);

        // Si la expresion era una suma
        if(add){

            // Simplificamos todos los terminos de la suma
            for(int i = 0; i < add->terms.size(); i++){
                add->terms[i] = simplify(add->terms[i]);
            }

            // Aqui acumularemos todas las constantes
            int constant = 0;

            // Aqui guardaremos los terminos
            // que NO son constantes
            vector<Expr*> newTerms;

            // Recorremos todos los terminos
            for(Expr* term : add->terms){

                // Intentamos convertir el termino a numero
                NumberExpr* num =
                    dynamic_cast<NumberExpr*>(term);

                // Si era un numero
                if(num){

                    // Lo sumamos al acumulador
                    constant += num->value;
                }

                // Si NO era un numero
                else{

                    // Lo dejamos como termino normal
                    newTerms.push_back(term);
                }
            }

            // Ahora intentamos combinar terminos semejantes
            // ejemplo:
            // 2x + 3x = 5x
            for(int i = 0; i < newTerms.size(); i++){

                for(int j = i + 1; j < newTerms.size(); j++){

                    // Coeficiente del termino A
                    int coeffA;

                    // Parte algebraica del termino A
                    Expr* termA;

                    // Coeficiente del termino B
                    int coeffB;

                    // Parte algebraica del termino B
                    Expr* termB;

                    // Extraemos coeficiente y termino
                    // ejemplo:
                    // 3*x -> coeff = 3, term = x
                    extractCoefficient(
                        newTerms[i],
                        coeffA,
                        termA
                    );

                    extractCoefficient(
                        newTerms[j],
                        coeffB,
                        termB
                    );

                    // Si la parte algebraica es igual
                    // entonces son terminos semejantes
                    if(equals(termA, termB)){

                        // Creamos el nuevo termino combinado
                        // ejemplo:
                        // 2x + 3x -> 5x
                        newTerms[i] =
                            new MulExpr({ new NumberExpr(coeffA + coeffB),termA });

                        // Eliminamos el termino viejo
                        newTerms.erase(newTerms.begin() + j);

                        // Retrocedemos j porque el vector se corrio
                        j--;
                    }
                }
            }

            // Si habia una constante distinta de 0
            // la agregamos al final
            if(constant != 0){
                newTerms.push_back(new NumberExpr(constant));
            }

            // Si no quedaron terminos
            // entonces el resultado es 0
            if(newTerms.size() == 0){
                return new NumberExpr(0);
            }

            // Si solo quedo un termino
            // retornamos directamente ese termino
            if(newTerms.size() == 1){
                return newTerms[0];
            }

            // Retornamos la suma simplificada
            return new AddExpr(newTerms);
        }

        // Si no entro en ningun caso
        // retornamos la expresion original
        return expr;
    }
};

// Esta clase se encarga de normalizar expresiones para que tengan el mismo orden, es decir (x+y) + (y+x) -> (x+y) + (x+y)
class Normalizer{
public:

    // Funcion principal de normalizacion, recibe una expresion y devuelve una version ordenada de esta
    Expr* normalize(Expr* expr){

        // Si la expresion es un numero
        // entonces ya esta normalizada
        if(dynamic_cast<NumberExpr*>(expr)){
            return expr;
        }

        // Si la expresion es una variable se queda igual
        if(dynamic_cast<VariableExpr*>(expr)){
            return expr;
        }

        // Intentamos convertir la expresion a suma
        AddExpr* add = dynamic_cast<AddExpr*>(expr);

        // Si efectivamente era una suma
        if(add){

            // Primero normalizamos todos los terminos de forma recursiva
            for(int i = 0; i < add->terms.size(); i++){
                add->terms[i] = normalize(add->terms[i]);
            }

            // Ordenamos todos los terminos lexicograficamente usando
            sort( add->terms.begin(), add->terms.end(),

                // Funcion lambda de comparacion
                [](Expr* a, Expr* b){

                    // Compara los strings de ambas expresiones
                    return a->toString() < b->toString();
                }
            );

            // Retornamos la suma normalizada
            return expr;
        }

        // Intentamos convertir la expresion a multiplicacion
        MulExpr* mul = dynamic_cast<MulExpr*>(expr);

        // Si efectivamente era una multiplicacion
        if(mul){

            // Normalizamos todos los factores recursivamente como en la suma
            for(int i = 0; i < mul->factors.size(); i++){
                mul->factors[i] = normalize(mul->factors[i]);
            }

            // Ordenamos los factores lexicograficamente
            sort( mul->factors.begin(), mul->factors.end(),

                // Lambda de comparacion
                [](Expr* a, Expr* b){

                    // Compara usando la representacion string
                    return a->toString() < b->toString();
                }
            );

            // Retornamos la multiplicacion normalizada
            return expr;
        }

        // Intentamos convertir la expresion a potencia
        PowExpr* pow = dynamic_cast<PowExpr*>(expr);

        // Si era una potencia
        if(pow){

            // Normalizamos la base
            pow->base = normalize(pow->base);

            // Normalizamos el exponente
            pow->exponent = normalize(pow->exponent);
        }

        // Retornamos la expresion normalizada
        return expr;
    }
};


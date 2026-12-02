#include <array>
#include "header.h"

string phonetic_algorithm(participle elem, int end_length) // Фонетический алгоритм
{
    // Все созвучные гласные/согласные приводим к одной конкретной
    string str = elem.word;
    int indent = end_length - elem.end_of_word.length(); // Отступ
    int index = static_cast<int>(str.size() - elem.end_of_word.size());
    for (int i = index - indent; i < index; i++)
    {
        if (str[i] == 'ё')
            str[i] = 'о';
        else if (str[i] == 'я')
            str[i] = 'а';
        else if (str[i] == 'ы')
            str[i] = 'и';
        else if (str[i] == 'к')
            str[i] == 'г';
    }
    return str;
}

vector<pair<size_t, size_t>> find_rhyme_pairs(const vector<participle>& words)
{
    vector<pair<size_t, size_t>> pairs;
    for (size_t i = 0; i < words.size(); ++i)
        for (size_t j = i + 1; j < words.size(); ++j)
            if (search_rhyms(words[i], words[j]))
                pairs.emplace_back(i, j);
    return pairs;
}

namespace {
    using TableRow = array<string, 6>;
    const array<size_t, 6> widths = { 40, 17, 21, 47, 21, 47 };

    string sentence_numbers(const vector<int>& numbers)
    {
        string result;
        for (int number : numbers)
        {
            if (!result.empty()) result += ", ";
            result += to_string(number + 1);
        }
        return result;
    }

    void write_border(ostream& out)
    {
        size_t length = 3 * (widths.size() - 1);
        for (size_t width : widths) length += width;
        out << string(length, '-') << '\n';
    }

    void write_table_row(ostream& out, const TableRow& cells)
    {
        array<size_t, 6> offsets{};
        bool more;
        do
        {
            more = false;
            for (size_t col = 0; col < cells.size(); ++col)
            {
                const string& cell = cells[col];
                size_t start = offsets[col];
                size_t end = start + (std::min)(widths[col], cell.size() - start);
                if (end < cell.size())
                {
                    size_t space = cell.rfind(' ', end);
                    if (space != string::npos && space > start) end = space;
                }

                if (col != 0) out << " | ";
                out << left << setw(static_cast<int>(widths[col]))
                    << cell.substr(start, end - start);
                while (end < cell.size() && cell[end] == ' ') ++end;
                offsets[col] = end;
                if (end < cell.size()) more = true;
            }
            out << "\n";
        } while (more);
    }
}

bool save_rhymes_report(string report_file, const vector<participle>& words, const vector<pair<size_t, size_t>>& pairs)
{
    ofstream out(report_file + "_rhymes.txt");
    if (!out) return false;
    write_table_row(out, { "Рифмующаяся пара", "Всего сочетаний", "Сколько раз 1-е слово встречается в тексте",
                          "Предложения с 1-м словом", "Сколько раз 2-е слово встречается в тексте", "Предложения со 2-м словом" });
    write_border(out);
    auto sorted_pairs = pairs;
    for (auto& item : sorted_pairs)
        if (words[item.second].word < words[item.first].word)
            swap(item.first, item.second);
    sort(sorted_pairs.begin(), sorted_pairs.end(), [&](const auto& a, const auto& b) {
        if (a.first == b.first) return words[a.second].word < words[b.second].word;
        return words[a.first].word < words[b.first].word;
        });
    size_t number = 0;
    for (const auto& item : sorted_pairs)
    {
        const participle& first = words[item.first];
        const participle& second = words[item.second];
        write_table_row(out, { to_string(++number) + ". " + first.word + " — " + second.word,
                              to_string(1LL * first.count * second.count),
                              to_string(first.count), sentence_numbers(first.sentences),
                              to_string(second.count), sentence_numbers(second.sentences) });
    }
    out.close();
    return !out.fail();
}
bool save_sentences_report(string report_file, const vector<participle>& words, const vector<string>& sentences,
    const vector<pair<size_t, size_t>>& pairs)
{
    ofstream out(report_file + "_sentences.txt");
    if (!out) return false;
    out << "Предложения с найденными рифмами\n\n";
    vector<bool> in_pair(words.size(), false);
    for (const auto& pair : pairs)
    {
        in_pair[pair.first] = true;
        in_pair[pair.second] = true;
    }
    vector<string> labels(sentences.size());
    for (size_t i = 0; i < words.size(); ++i)
    {
        if (!in_pair[i]) continue;
        for (int index : words[i].sentences)
        {
            string& label = labels.at(index);
            if (!label.empty()) label += ", ";
            label += words[i].word;
        }
    }
    if (pairs.empty()) out << "Рифмующиеся пары не найдены.\n";
    for (size_t i = 0; i < sentences.size(); ++i)
    {
        if (!labels[i].empty())
            out << i + 1 << ") " << sentences[i] << " (" << labels[i] << ")\n";
    }
    out.close();
    return !out.fail();
}
void write_line(ofstream& f, char symb, int length) // Разделительная линия в отчете
{
    f << string(length, symb) << "\n";
}

void write_wrapped(ofstream& f, string text, int indent) // Запись текста с переносом по словам
{
    const int WIDTH = 72;
    int max_length = WIDTH - indent;
    string line = "";
    string word = "";
    text += ' ';
    for (int i = 0; i < text.length(); i++)
    {
        if (text[i] != ' ')
            word += text[i];
        else if (word != "")
        {
            if (line != "" && line.length() + 1 + word.length() > max_length)
            {
                f << string(indent, ' ') << line << "\n";// строка заполнена - переносим
                line = "";
            }
            if (line != "")
                line += ' ';
            line += word;
            word = "";
        }
    }
    if (line != "")
        f << string(indent, ' ') << line << "\n";
}

bool search_rhyms(participle elem_1, participle elem_2)     // Поиск рифмы между парой слов
{                                                           // Возвращает true, если рифма обнаружена
    bool result = false;                                    // если рифма не найдена возвращает false
    if (elem_1.end_of_word == elem_2.end_of_word)
    {
        string end = elem_1.end_of_word;

        int default_1 = default_stress(elem_1.word);
        int default_2 = default_stress(elem_2.word);
        bool special_1 = (elem_1.stress != -1) && (elem_1.stress != default_1);
        bool special_2 = (elem_2.stress != -1) && (elem_2.stress != default_2);

        if (special_1 || special_2)// хотя бы у одного слова ударение особое, сравниваем от ударных гласных
        {
            if (!special_1)
                elem_1.stress = default_1;
            if (!special_2)
                elem_2.stress = default_2;
            return stress_rhyme(elem_1, elem_2);
        }

        if (end == "вшись" || end == "вши")
            result = rhyme_with_ends_1(elem_1, elem_2, 2);
        else if (end == "шись")
            result = rhyme_with_ends_1(elem_1, elem_2, 2);
        else if (end == "ши")
            result = rhyme_with_ends_1(elem_1, elem_2, 2, 2);

        else if (end == "ув" || end == "ыв" || end == "ав" || end == "яв" ||
            end == "ив" || end == "ев")
            result = rhyme_with_ends_1(elem_1, elem_2, 1);
        else if (end == "ая" || end == "яя" || end == "уя" || end == "юя")
            result = rhyme_with_ends_1(elem_1, elem_2, 1);

        else if (end == "ясь" || end == "ась")
            result = rhyme_with_ends_2(elem_1, elem_2);

        else if (end == "ывая" || end == "ивая" || end == "евая")
            result = rhyme_with_ends_1(elem_1, elem_2, 2);
        else if (end.length() == 2)  // слова из словаря
            result = rhyme_with_ends_1(elem_1, elem_2, 0);
    }
    return result;
}

// Разделим функции поиска рифм под каждое из окончаний деепричастий
// Окончание 1 - "вшись", "шись", "вши"
bool rhyme_with_ends_1(participle elem_1, participle elem_2, int indent, int end_variant)// Сравнение слов на рифму по окончаниям
{                                                                                       // Возвращает true, если окончания дают потенциальную рифму                                 
    bool result = false;                                                                // иначе возвращает false
    string end = elem_1.end_of_word;
    int end_length = end.length() + indent;

    if (elem_1.word.size() < end_length || elem_2.word.size() < end_length) return false;
    if (indent > 0)     // Выпоняем фонетический алгоритм в месте отступа
    {
        elem_1.word = phonetic_algorithm(elem_1, end_length);
        elem_2.word = phonetic_algorithm(elem_2, end_length);
    }
    int idx_1 = elem_1.word.size() - end_length;
    int idx_2 = elem_2.word.size() - end_length;
    if ((idx_1 < 0) || (idx_2 < 0))     // в слове не хватает букв перед окончанием
        return false;       // ("кивая": перед "ивая" только одна буква)

    string sub_string_1 = elem_1.word.substr(idx_1, end_length);
    string sub_string_2 = elem_2.word.substr(idx_2, end_length);
    if (sub_string_1 == sub_string_2)
        result = true;
    else
    {
        if (end_variant == 2)
        {
            if (replacement_algorithm(sub_string_1, sub_string_2, 2))
                result = true;
        }
    }

    return result;
}


// Окончания ясь/ась: сколько букв перед окончанием сравнивать,
// зависит от буквы, которая стоит перед "ясь"/"ась"
int sya_indent(string word, string end)
{
    int length = word.length();
    char before = word[length - end.length() - 1]; // буква перед "ясь"/"ась"
    int indent = 0; // смеясь, боясь: сравниваем "ясь"

    if ((length >= 6) && ((word.rfind("иваясь") == length - 6) || (word.rfind("ываясь") == length - 6)))
        indent = 4;
    else if (before == 'а' || before == 'я')
        indent = 2;
    else if (ru_consonants(before) || is_vowel(before))
        indent = 1;
    return indent;
}

bool rhyme_with_ends_2(participle elem_1, participle elem_2)      // Сравнение слов на рифму по окончаниям на ась/ясь
{                                                                 // Возвращает true, если окончания дают потенциальную рифму
    bool result = false;                                          // иначе возвращает false
    int indent_1 = sya_indent(elem_1.word, elem_1.end_of_word);
    int indent_2 = sya_indent(elem_2.word, elem_2.end_of_word);

    if (indent_1 == indent_2)
        result = rhyme_with_ends_1(elem_1, elem_2, indent_1);

    return result;
}

bool replacement_algorithm(string end_1, string end_2, int reverse_position) // Алгоритм замены буквы для проверки равенства окончаний 
{                                         // Возвращает true, если из 1-го окончания можно получить 2-е заменив 1 букву (на позиции reverse_position)                               
    bool result = true;                   // иначе false                                                
    if (end_1.length() == end_2.length())
    {
        int true_pos = end_1.length() - reverse_position;
        for (int i = 0; i < end_1.length(); i++)
        {
            if (end_1[i] != end_2[i])
            {
                if (i != true_pos)
                {
                    result = false;
                    break;
                }
            }
        }
    }
    return result;
}

int default_stress(string str)      // Ударение "по умолчанию" для деепричастий
{
    if (ends_with(str, "сь"))
        str.erase(str.length() - 2);
    int length = str.length();
    int result;

    if (ends_with(str, "вши"))
        result = last_vowel_before(str, length - 3);
    else if (ends_with(str, "ши"))
        result = last_vowel_before(str, length - 2);
    else if (ends_with(str, "в"))
        result = last_vowel_before(str, length - 1);
    else if (is_vowel(str[length - 1]))
    {
        if ((length > 1) && is_vowel(str[length - 2]))
            result = length - 2;
        else
            result = length - 1;
    }
    else
        result = last_vowel_before(str, length);
    return result;
}

bool stress_rhyme(participle elem_1, participle elem_2)         // Рифма по ударению. Сравниваем куски от ударной гласной до конца
{
    string part_1 = normalize_vowels(elem_1.word.substr(elem_1.stress));
    string part_2 = normalize_vowels(elem_2.word.substr(elem_2.stress));
    return part_1 == part_2;
}

string normalize_vowels(string str)// Приведение созвучных гласных к одной
{
    for (int i = 0; i < str.length(); i++)
    {
        if (str[i] == 'ё')
            str[i] = 'о';
        else if (str[i] == 'я')
            str[i] = 'а';
        else if (str[i] == 'ю')
            str[i] = 'у';
        else if (str[i] == 'ы')
            str[i] = 'и';
    }
    return str;
}
#ifndef MONEY_H
#define MONEY_H

int parse_amount(const char *s, long *kurus);   // "12.5" -> 1250, 
void format_money(long kurus, char *buf);       // 1250 -> "12.50",

#endif
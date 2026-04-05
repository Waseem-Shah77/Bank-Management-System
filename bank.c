#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Account {
    int accNo;
    char name[50];
    float balance;
};

// --- HELPER FUNCTIONS ---

void decode_url(char *src) {
    for (; *src; src++) if (*src == '+') *src = ' ';
}

void parse_value(char *data, char *key, char *output) {
    char *found = strstr(data, key);
    if (found) sscanf(found + strlen(key) + 1, "%[^&]", output);
}

void render_page(char *title, char *content, char *color) {
    printf("Content-Type: text/html\n\n");
    printf("<html><head><style>"
           "body { font-family: sans-serif; background: #f1f5f9; display: flex; justify-content: center; align-items: center; height: 100vh; margin: 0; }"
           ".card { background: white; padding: 40px; border-radius: 20px; box-shadow: 0 10px 30px rgba(0,0,0,0.1); text-align: center; border-top: 8px solid %s; min-width: 350px; }"
           "h1 { color: %s; margin-bottom: 10px; } p { color: #64748b; font-size: 1.1rem; }"
           ".btn { display: inline-block; margin-top: 25px; padding: 12px 30px; background: %s; color: white; text-decoration: none; border-radius: 8px; font-weight: bold; transition: 0.3s; }"
           "</style><meta http-equiv='refresh' content='4;url=/index.html'></head><body>"
           "<div class='card'><h1>%s</h1><p>%s</p><p style='font-size: 0.8rem;'>Auto-redirecting in 4s...</p>"
           "<a href='/index.html' class='btn'>Back to Dashboard</a></div>"
           "</body></html>", color, color, color, title, content);
}

// --- LOGIC FUNCTIONS ---

void handle_create(char *data) {
    FILE *fp = fopen("bank.dat", "ab");
    struct Account acc;
    char val[50];
    parse_value(data, "accNo", val); acc.accNo = atoi(val);
    parse_value(data, "name", acc.name); decode_url(acc.name);
    parse_value(data, "balance", val); acc.balance = atof(val);
    fwrite(&acc, sizeof(acc), 1, fp);
    fclose(fp);
    char msg[100]; sprintf(msg, "Account for %s successfully secured.", acc.name);
    render_page("Registration Success", msg, "#2563eb");
}

void handle_transaction(char *data, int is_deposit) {
    FILE *fp = fopen("bank.dat", "rb+");
    struct Account acc;
    char val[50], msg[100];
    int target, found = 0;
    float amt;
    parse_value(data, "accNo", val); target = atoi(val);
    parse_value(data, "amount", val); amt = atof(val);

    while (fread(&acc, sizeof(acc), 1, fp)) {
        if (acc.accNo == target) {
            if (!is_deposit && acc.balance < amt) {
                render_page("Transaction Failed", "Insufficient funds in account.", "#ef4444");
                fclose(fp); return;
            }
            acc.balance += (is_deposit ? amt : -amt);
            fseek(fp, -sizeof(acc), SEEK_CUR);
            fwrite(&acc, sizeof(acc), 1, fp);
            found = 1; break;
        }
    }
    fclose(fp);
    if (found) {
        sprintf(msg, "New Balance for %s: $%.2f", acc.name, acc.balance);
        render_page("Success", msg, "#10b981");
    } else render_page("Error", "Account number not found.", "#ef4444");
}

void handle_display(char *data) {
    FILE *fp = fopen("bank.dat", "rb");
    struct Account acc;
    char val[50], msg[150];
    int target, found = 0;
    parse_value(data, "accNo", val); target = atoi(val);

    while (fread(&acc, sizeof(acc), 1, fp)) {
        if (acc.accNo == target) {
            decode_url(acc.name);
            sprintf(msg, "Holder: <b>%s</b><br>Current Balance: <b>$%.2f</b>", acc.name, acc.balance);
            render_page("Account Summary", msg, "#2563eb");
            found = 1; break;
        }
    }
    fclose(fp);
    if (!found) render_page("Error", "Account does not exist.", "#ef4444");
}

int main() {
    char *len_str = getenv("CONTENT_LENGTH");
    if (!len_str) return 0;
    int len = atoi(len_str);
    char *data = malloc(len + 1);
    fgets(data, len + 1, stdin);

    char action[20];
    parse_value(data, "action", action);

    if (strcmp(action, "create") == 0) handle_create(data);
    else if (strcmp(action, "deposit") == 0) handle_transaction(data, 1);
    else if (strcmp(action, "withdraw") == 0) handle_transaction(data, 0);
    else if (strcmp(action, "display") == 0) handle_display(data);

    free(data);
    return 0;
}
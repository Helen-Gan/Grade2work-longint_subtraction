#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

typedef struct Node {
    int data;
    struct Node* prev;
    struct Node* next;
} Node,* LongNum;

void remove_spaces_commas(char* str) {          
    int count = 0;
    for (int i = 0; str[i]; i++) {
        if (str[i] != ' ' && str[i] != ',') {
            str[count] = str[i];
            count++;
        }
    }
    str[count] = '\0';
}

Node* create_node(int data) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    new_node->data = data;
    new_node->prev = NULL;
    new_node->next = NULL;   
    return new_node;
}

void free_list(LongNum num) {
    if (!num) return;
    
    Node* current = num->next;
    while (current != NULL) {
        Node* temp = current;
        current = current->next;
        free(temp);
    }
    free(num);
}

void insert_front(LongNum* list, int data) {  
    Node* new_node = create_node(data);   
    if (*list != NULL) {  
        (*list)->prev = new_node;
        new_node->next = *list;   
    }
    *list = new_node;   
}

LongNum store_in_list(char* num, char* key) {
    int len = strlen(num);  
    int start = 0;
    *key = '+'; 
    if (num[0] == '+' || num[0] == '-') {   //直接在最开始就处理符号位
        *key = num[0];     
        start = 1;     
    }
    LongNum list = NULL;         
    int sum = 0;            
    int digit_count = 0;     
    int power = 1;           
    for (int i = len - 1; i >= start; i--) {    
        if (!isdigit(num[i])) {  
            fprintf(stderr, "Invalid character: %c\n", num[i]); 
            exit(EXIT_FAILURE); 
        }
        sum += (num[i] - '0') * power;
        power *= 10;
        digit_count++;  
        if (digit_count == 4 || i == start) { 
            insert_front(&list, sum);      
            sum = 0;                     
            power = 1;                  
            digit_count = 0;           
        }
    }
    return list;          
}

Node* get_tail(LongNum list) { 
    if (!list) return NULL;     
    Node* curr = list;           
    while (curr->next) curr = curr->next; 
    return curr;  
}

int compare(LongNum a, LongNum b) {     
    Node *pa = a, *pb = b;   
    int lenA = 0, lenB = 0;  
    while (pa) { lenA++; pa = pa->next; }  
    while (pb) { lenB++; pb = pb->next; }
    if (lenA != lenB) return lenA - lenB;   //如果是正数 A>B

    pa = a; pb = b;  
    while (pa && pb) {    
        if (pa->data != pb->data)
            return pa->data - pb->data;   //如果是负数 B>A
        pa = pa->next;                  
        pb = pb->next;
    }
    return 0;
}

LongNum add(LongNum a, LongNum b) {  
    LongNum result = NULL;
    int carry = 0;   //进位

    Node *a_tail = get_tail(a);
    Node *b_tail = get_tail(b);
    
    while (a_tail || b_tail || carry) { 
        int valA = a_tail ? a_tail->data : 0; 
        int valB = b_tail ? b_tail->data : 0; // 修正为b_tail
        int total = valA + valB + carry; 
        carry = total / 10000;
        int value = total % 10000;
        insert_front(&result, value);  
        a_tail = a_tail ? a_tail->prev : NULL; 
        b_tail = b_tail ? b_tail->prev : NULL;
    }
    return result;  
}
   
LongNum subtract(LongNum a, LongNum b) {  
    LongNum result = NULL;
    int borrow = 0;  
    Node *a_tail = get_tail(a);
    Node *b_tail = get_tail(b);
    while (a_tail || b_tail || borrow) {
        int valA = (a_tail ? a_tail->data : 0) - borrow;  //处理了null,已经解决了安全问题了

        borrow = 0;

        int valB = b_tail ? b_tail->data : 0;

        if (valA < valB) {
            valA += 10000;
            borrow = 1;
        }

        int value = valA - valB;
        insert_front(&result, value);

        if (a_tail) a_tail = a_tail->prev;
        if (b_tail) b_tail = b_tail->prev;
    }
    // 去除前导零
    while (result && result->data == 0 && result->next != NULL) {
        Node* temp = result;
        result = result->next;
        free(temp);
    }
    return result;
}

void print_number(LongNum num, char sign) {  //符号位main传进来的
    if (!num) {
        printf("0\n");  //不存在直接0
        return;
    }
    Node* curr = num;
    // 跳过前导零
    while (curr->next != NULL && curr->data == 0) {
        curr = curr->next;
    }
    
    if (sign == '-' && !(curr->data == 0 && curr->next == NULL)) {
        printf("-");
    }
    printf("%d", curr->data);
    curr = curr->next;
    while (curr != NULL) {
        printf(",%04d", curr->data);
        curr = curr->next;
    }
    printf("\n");
}

int main() {
    char num1[1000], num2[1000], op, k1, k2;                             

    printf("Enter first number: ");    
    fgets(num1, sizeof(num1), stdin); 
    num1[strcspn(num1, "\n")] = '\0';  //处理换行符
    remove_spaces_commas(num1);      
    LongNum list1 = store_in_list(num1, &k1);  

    printf("Enter operator (+/-): ");
    scanf(" %c", &op);  
    getchar();   //处理换行符

    printf("Enter second number: ");
    fgets(num2, sizeof(num2), stdin);
    num2[strcspn(num2, "\n")] = 0;
    remove_spaces_commas(num2);
    LongNum list2 = store_in_list(num2, &k2);

    if (op == '-') {
        k2 = (k2 == '+') ? '-' : '+';
    }

    int cmp = compare(list1, list2);   //看是正数还是负数
    char res_sign = '+';              //默认结果输出正数
    LongNum result = NULL;

    if (k1 == k2) { 
        result = add(list1, list2);   //加法不分大小 
        res_sign = k1;
    } 
    else {        
        if (cmp >= 0) {  //A>B
            result = subtract(list1, list2);
            res_sign = k1;
        } else {
            result = subtract(list2, list1);
            res_sign = k2;
        }
    }

    printf("Result: ");
    print_number(result, res_sign);

    free_list(list1);
    free_list(list2);
    free_list(result);

    return 0;
}
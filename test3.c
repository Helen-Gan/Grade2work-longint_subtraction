#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Node {
    int data;
    struct Node* prev;
    struct Node* next;
} Node, *Number;

// 预处理，移除字符串中的空格和逗号
void remove_spaces(char* str) {
    int count = 0;
    for (int i = 0; i < strlen(str); i++) {
        if (str[i] != ' ' && str[i] != ',') {
            str[count] = str[i];
            count++;
        }
    }
    str[count] = '\0';
}

// 将字符数组转换为长整数存入链表
Number store_in_list(char* num) {
    remove_spaces(num);
    int len = strlen(num);
    if (len == 0) {
        return NULL;
    }

    Number head = NULL;
    Number tail = NULL;
    int current = len - 1;

    while (current >= 0) {
        int sum = 0;
        int factor = 1;
        for (int j = 0; j < 4 && j >= 0; j++) {
            if(num[current]>=)
            int current_digit = num[current] - '0';
            sum += current_digit * factor;
            factor *= 10;
            current--;
        }
        Node* new_node = (Node*)malloc(sizeof(Node));
        new_node->data = sum;
        new_node->prev = NULL;
        new_node->next = head;
        if(head!=NULL){
            head = new_node;
        }
        new_node->next = head;
        if(current==0 && num[current]=='-'){
            
        }
    }
    return head;
}

// 打印链表
void print_list(Number head) {
    if (head == NULL) {
        printf("0");
        return;
    }

    Number current = head;
    int first = 1;

    while (current != NULL) {
        if (!first) {
            printf(",");
        }
        printf("%04d", current->data);
        first = 0;
        current = current->next;
    }
}

// 反转链表
Number reverse_list(Number head) {
    if (head == NULL || head->next == NULL) {
        return head;
    }

    Number prev = NULL;
    Number current = head;
    while (current != NULL) {
        Number next_node = current->next;
        current->next = prev;
        current->prev = next_node;
        prev = current;
        current = next_node;
    }
    return prev;
}

// 加法运算
Number add(Number num1, Number num2) {
    Number result = NULL;
    Number current1 = reverse_list(num1);
    Number current2 = reverse_list(num2);
    int carry = 0;

    while (current1 != NULL || current2 != NULL || carry > 0) {
        int sum = carry;
        if (current1 != NULL) {
            sum += current1->data;
            current1 = current1->next;
        }
        if (current2 != NULL) {
            sum += current2->data;
            current2 = current2->next;
        }

        Node* new_node = (Node*)malloc(sizeof(Node));
        new_node->data = sum % 10000;
        new_node->prev = NULL;
        new_node->next = result;

        if (result != NULL) {
            result->prev = new_node;
        }
        result = new_node;

        carry = sum / 10000;
    }

    return result;
}

// 减法运算
Number subtract(Number num1, Number num2) {
    Number result = NULL;
    Number current1 = reverse_list(num1);
    Number current2 = reverse_list(num2);
    int borrow = 0;

    while (current1 != NULL || current2 != NULL) {
        int diff = (current1 ? current1->data : 0) - borrow;
        if (current2) {
            diff -= current2->data;
        }

        if (diff < 0) {
            diff += 10000;
            borrow = 1;
        } else {
            borrow = 0;
        }

        Node* new_node = (Node*)malloc(sizeof(Node));
        new_node->data = diff % 10000;
        new_node->prev = NULL;
        new_node->next = result;

        if (result != NULL) {
            result->prev = new_node;
        }
        result = new_node;

        if (current1) {
            current1 = current1->next;
        }
        if (current2) {
            current2 = current2->next;
        }
    }

    // 处理前导零
    while (result != NULL && result->data == 0) {
        Number temp = result;
        result = result->next;
        free(temp);
    }

    return result;
}

// 释放链表内存
void free_list(Number head) {
    while (head != NULL) {
        Number temp = head;
        head = head->next;
        free(temp);
    }
}

int main() {
    char* num1 = (char*)malloc(10000 * sizeof(char));
    char* num2 = (char*)malloc(10000 * sizeof(char));

    printf("请输入第一个长整数：");
    scanf("%9999s", num1);
    printf("请输入第二个长整数：");
    scanf("%9999s", num2);

    Number number1 = store_in_list(num1);
    Number number2 = store_in_list(num2);

    printf("加法结果：");
    Number sum = add(number1, number2);
    print_list(sum);
    printf("\n");

    printf("减法结果：");
    Number difference = subtract(number1, number2);
    print_list(difference);
    printf("\n");

    // 释放内存
    free_list(number1);
    free_list(number2);
    free_list(sum);
    free_list(difference);

    free(num1);
    free(num2);

    return 0;
}
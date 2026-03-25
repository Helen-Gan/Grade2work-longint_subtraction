#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// 双向循环链表节点结构
typedef struct Node {
    int data;          // 存储4位数字
    struct Node* prev;  // 前驱指针
    struct Node* next;  // 后继指针
} Node,*LongNum;       // 长整数类型定义

/*----------- 工具函数 -----------*/
// 创建新节点（自动循环指向自身）
Node* create_node(int data) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    new_node->data = data;
    new_node->prev = NULL;
    new_node->next = NULL;
    return new_node;
}

// 删除字符串中的空格和逗号
void sanitize_input(char* str) {
    int write_idx = 0;
    for (int i = 0; str[i]; i++) {
        if (str[i] != ' ' && str[i] != ',') {
            str[write_idx++] = str[i];
        }
    }
    str[write_idx] = '\0';
}

// 释放链表内存
void free_list(LongNum num) {
    if (!num) return;
    
    Node* current = num->next;
    while (current != num) {
        Node* temp = current;
        current = current->next;
        free(temp);
    }
    free(num);
}

/*----------- 核心功能 -----------*/
// 将字符串转换为链表存储（修复符号处理）
LongNum parse_number(const char* str, char* sign) {
    LongNum list = NULL;
    *sign = '+';
    int start = 0;
    
    // 处理符号
    if (str[0] == '+' || str[0] == '-') {
        *sign = str[0];
        start = 1;
    }

    int segment = 0;    // 当前四位数字
    int digit_count = 0; // 当前位数计数
    int power = 1;      // 位权值

    // 从字符串末尾开始处理（保证低位在前）
    for (int i = strlen(str) - 1; i >= start; i--) {
        if (!isdigit(str[i])) {
            fprintf(stderr, "非法字符: %c\n", str[i]);
            exit(EXIT_FAILURE);
        }

        segment += (str[i] - '0') * power;
        power *= 10;
        digit_count++;

        // 每四位或字符串结束时创建节点
        if (digit_count == 4 || i == start) {
            Node* new_node = create_node(segment);
            if (list) {
                // 维护循环链表结构
                new_node->next = list;
                new_node->prev = list->prev;
                list->prev->next = new_node;
                list->prev = new_node;
            }
            list = new_node;  // 新节点成为头节点
            
            segment = 0;
            digit_count = 0;
            power = 1;
        }
    }
    return list;
}

// 获取绝对值较大的数（优化比较逻辑）
int compare_magnitude(LongNum a, LongNum b) {
    // 比较链表长度
    Node *pa = a, *pb = b;
    int lenA = 0, lenB = 0;
    if (a) do { lenA++; pa = pa->next; } while (pa != a);
    if (b) do { lenB++; pb = pb->next; } while (pb != b);
    if (lenA != lenB) return lenA - lenB;

    // 逐位比较高位数字
    pa = a ? a->prev : NULL; // 最高位在链表尾部
    pb = b ? b->prev : NULL;
    while (pa && pb && pa != a && pb != b) {
        if (pa->data != pb->data)
            return pa->data - pb->data;
        pa = pa->prev;
        pb = pb->prev;
    }
    return 0;
}

// 加法运算（修复操作数错误）
LongNum add_numbers(LongNum a, LongNum b) {
    LongNum result = NULL;
    int carry = 0;
    
    Node *a_ptr = a ? a->prev : NULL; // 从最低位开始
    Node *b_ptr = b ? b->prev : NULL;
    int first_iteration = 1;

    do {
        int valA = a_ptr ? a_ptr->data : 0;
        int valB = b_ptr ? b_ptr->data : 0;
        int sum = valA + valB + carry;
        
        carry = sum / 10000;
        Node* new_node = create_node(sum % 10000);
        
        // 维护结果链表
        if (result) {
            new_node->next = result;
            new_node->prev = result->prev;
            result->prev->next = new_node;
            result->prev = new_node;
        }
        result = new_node;

        // 移动指针
        a_ptr = a_ptr ? (a_ptr == a ? NULL : a_ptr->prev) : NULL;
        b_ptr = b_ptr ? (b_ptr == b ? NULL : b_ptr->prev) : NULL;
        
        // 处理最高位进位
        if (!a_ptr && !b_ptr && carry) {
            new_node = create_node(carry);
            new_node->next = result;
            new_node->prev = result->prev;
            result->prev->next = new_node;
            result->prev = new_node;
            carry = 0;
        }
    } while (a_ptr || b_ptr || carry);

    return result;
}

// 减法运算（修复借位逻辑）
LongNum subtract_numbers(LongNum larger, LongNum smaller) {
    LongNum result = NULL;
    int borrow = 0;
    
    Node *l_ptr = larger->prev; // 从最低位开始
    Node *s_ptr = smaller->prev;

    do {
        int valL = l_ptr->data - borrow;
        int valS = s_ptr ? s_ptr->data : 0;
        borrow = 0;

        if (valL < valS) {
            valL += 10000;
            borrow = 1;
        }
        
        Node* new_node = create_node(valL - valS);
        
        // 维护结果链表
        if (result) {
            new_node->next = result;
            new_node->prev = result->prev;
            result->prev->next = new_node;
            result->prev = new_node;
        }
        result = new_node;

        // 移动指针
        l_ptr = (l_ptr == larger) ? NULL : l_ptr->prev;
        s_ptr = s_ptr ? (s_ptr == smaller ? NULL : s_ptr->prev) : NULL;
    } while (l_ptr || s_ptr || borrow);

    // 删除前导零
    while (result->next != result && result->data == 0) {
        Node* temp = result;
        result->next->prev = result->prev;
        result->prev->next = result->next;
        result = result->next;
        free(temp);
    }

    return result;
}

/*----------- 输入输出 -----------*/
// 格式化输出（修复前导零问题）
void print_result(LongNum num, char sign) {
    if (!num || (num->data == 0 && num->next == num)) {
        printf("0\n");
        return;
    }

    // 处理符号
    if (sign == '-') printf("-");

    Node* current = num;
    int is_first = 1;

    // 遍历循环链表
    do {
        if (is_first) {
            printf("%d", current->data);
            is_first = 0;
        } else {
            printf(",%04d", current->data);
        }
        current = current->next;
    } while (current != num);

    printf("\n");
}

/*----------- 主控逻辑 -----------*/
int main() {
    char num1_str[1000], num2_str[1000];
    char op, sign1, sign2;

    // 输入处理
    printf("input num1: ");
    fgets(num1_str, sizeof(num1_str), stdin);
    num1_str[strcspn(num1_str, "\n")] = '\0';
    sanitize_input(num1_str);
    LongNum num1 = parse_number(num1_str, &sign1);

    printf("input op (+/-): ");
    scanf("%c", &op);
    getchar(); // 清除换行符

    printf("input num2: ");
    fgets(num2_str, sizeof(num2_str), stdin);
    num2_str[strcspn(num2_str, "\n")] = '\0';
    sanitize_input(num2_str);
    LongNum num2 = parse_number(num2_str, &sign2);

    // 统一处理减法为加法
    if (op == '-') {
        sign2 = (sign2 == '+') ? '-' : '+';
    }

    // 计算逻辑
    char result_sign = '+';
    LongNum result = NULL;
    int cmp = compare_magnitude(num1, num2);

    if (sign1 == sign2) {
        result = add_numbers(num1, num2);
        result_sign = sign1;
    } else {
        if (cmp >= 0) {
            result = subtract_numbers(num1, num2);
            result_sign = sign1;
        } else {
            result = subtract_numbers(num2, num1);
            result_sign = sign2;
        }
    }

    // 处理全零结果
    if (!result || (result->data == 0 && result->next == result)) {
        result_sign = '+';
    }

    // 输出结果
    printf("result: ");
    print_result(result, result_sign);

    // 释放内存
    free_list(num1);
    free_list(num2);
    free_list(result);

    return 0;
}
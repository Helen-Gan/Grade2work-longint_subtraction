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

//把结点，从头，插入链表
void insert_front(LongNum* list, int data) {  
    Node* new_node = create_node(data);   
    if (*list != NULL) {  
        (*list)->prev = new_node;
        new_node->next = *list;   
    }
    *list = new_node;   
}

LongNum store_in_list(char* num, char* key) {  //指针类型不是就必须只能存字符串的  也可以只存一个字符
    int len = strlen(num);  
    int start = 0;
    *key = '+'; 
    if (num[0] == '+' || num[0] == '-') {   
        *key = num[0];     //往这个地址里 存储num[0]所代表的这个字符  用这种方式获取字符 然后传回main函数
        start = 1;     
    }
    LongNum list = NULL;         //处理结点
    int sum = 0;            //当前4位数字
    int digit_count = 0;     //当前位数计数
    int power = 1;           //位权值
    for (int i = len - 1; i >= start; i--) {    
        if (!isdigit(num[i])) {  
            fprintf(stderr, "Invalid character: %c\n", num[i]); 
            exit(EXIT_FAILURE); 
        }
        sum += (num[i] - '0') * power;
        power *= 10;
        digit_count++;  
        // 每四位或字符串结束时创建节点             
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

int compare(LongNum a, LongNum b) {     //******** */
    // 比较链表长度
    Node *pa = a, *pb = b;   //长整数 找两个链表重新存起来
    int lenA = 0, lenB = 0;  
    while (pa) { lenA++; pa = pa->next; }  
    while (pb) { lenB++; pb = pb->next; }
    if (lenA != lenB) return lenA - lenB; 

    pa = a; pb = b;  
    while (pa && pb) {    
        if (pa->data != pb->data)
            return pa->data - pb->data;   // 数字相减？
        pa = pa->next;                  //还是那个问题，如果是负数该怎么办？
        pb = pb->next;
    }
    return 0;
}

LongNum add(LongNum a, LongNum b) {  
    LongNum result = NULL;
    int carry = 0;   

    Node *a_tail = get_tail(a);
    Node *b_tail = get_tail(b);
    
    while (a_tail || b_tail || carry) {  //或关系  只要有一个存在就加
        int valA = a_tail ? a_tail->data : 0; 
        int valB = a_tail ? a_tail->data : 0;
        int total = valA + valB + carry; 
        carry = total / 10000;
        int value = total % 10000;
        insert_front(&result, value);  
        a_tail = a_tail ? a_tail->prev : NULL; 
        b_tail = b_tail ? b_tail->prev : NULL;
    }
    if(carry==1){
        insert_front(&result,1);   
    }
    return result;   //返回链表
}
   
LongNum subtract(LongNum a, LongNum b) {  
    LongNum result = NULL;
    int borrow = 0;  
    Node *a_tail = get_tail(a);
    Node *b_tail = get_tail(b);
    while (a_tail && b_tail && borrow || a_tail && borrow) {         // 如果b_tail不存在  a_tail存在 怎么减？   哪也还是得处理减法结点吧？
        int valA = a_tail->data - borrow;    
        int valB = b_tail ? b_tail->data : 0;
        borrow = 0;           
        if (valA < valB) {  
            valA += 10000;    
            borrow = 1;
        }         
        int value = valA - valB;       
        insert_front(&result, value);   //int 默认8位二进制  //输出会自动补0吗？  怎么处理0的问题 ？ ？
        a_tail = a_tail->prev;
        b_tail = b_tail->prev ;   
    }       
    return result; //返回到哪里？
}

void print_number(LongNum num, char sign){   // %04d 解决补0的问题
    if (!num) {
        printf("0\n"); 
        return; 
    } 
    if (sign == '-') printf("-");
    Node* curr = num;    //不要 直接把操作作用在 num上
    printf("%d,", curr->data);  //避免头结点补0
    curr = curr->next;
    while (curr) {
        printf("%04d,", curr->data); 
        curr = curr->next;
    }
    printf("\n");
}


int main() {
    char num1[1000], num2[1000], op, k1, k2;      //符号位是需要函数 处理并传入的                            

    printf("Enter first number: ");    
    fgets(num1, sizeof(num1), stdin); 
    num1[strcspn(num1, "\n")] = '\0';   //获取字符1 去掉换行符
    remove_spaces_commas(num1);      //预处理字符串
    LongNum list1 = store_in_list(num1, &k1);   //然后返回处理好后的长整数链表      //传入符号位k1的存储地址

    printf("Enter operator (+/-): ");
    scanf(" %c", &op);  //输入运算符
    getchar();  //清除缓存区中的换行符

    printf("Enter second number: ");
    fgets(num2, sizeof(num2), stdin);
    num2[strcspn(num2, "\n")] = 0;
    remove_spaces_commas(num2);
    LongNum list2 = store_in_list(num2, &k2);

    
    if (op == '-') {
        k2 = (k2 == '+') ? '-' : '+';
    }

    int cmp = compare(list1, list2);  //差值是用来干嘛的
    char res_sign = '+';
    LongNum result = NULL;

    if (k1 == k2) { 
        result = add(list1, list2);
        res_sign = k1;
    } else {        
        if (cmp >= 0) {
            result = subtract(list1, list2);
            res_sign = k1;
        } else {
            result = subtract(list2, list1);
            res_sign = k2;
        }
    }

    // 处理全零情况
    if (!result) {
        printf("Result: 0\n");
    } else {
        printf("Result: ");
        print_number(result, res_sign);
    }

    free_list(list1);
    free_list(list2);
    free_list(result);

    return 0;
}


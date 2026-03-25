#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>  // 时间相关操作

#define M 3        // B+树阶数
#define LENGTH 50  // 书名/作者最大长度

/* 数据结构定义 */
typedef struct Book {
    int number;         // 书号（关键字）
    char name[LENGTH];  
    char author[LENGTH];
    int total;          
    int current;        
} Book;

typedef struct BPlusNode {
    bool is_leaf;       
    int keynum;         
    int keys[M+1];      // 关键字数组（允许临时溢出）[6](@ref)
    
    union {
        struct BPlusNode* children[M+2]; // 非叶节点子指针（M+1个子节点+分裂缓冲）[9](@ref)
        struct {                         
            struct BPlusNode* prev;     // 叶子节点双向链表
            struct BPlusNode* next;     
            Book* books[M+1];           // 图书对象指针数组
        };
    };
    struct BPlusNode* parent;    // 父节点指针
} BPlusNode;

typedef struct BPlusTree {
    BPlusNode* root;
    BPlusNode* first_leaf;   //为什么总是要设置一个指针呢？   叶子节点确实也要指针    // 首叶指针（优化遍历）[5](@ref)
} BPlusTree;

/* 函数原型声明 */
BPlusNode* create_node(bool is_leaf);                                               //“创建新节点”函数    
void insert_to_parent(BPlusTree *tree, BPlusNode *left, int key, BPlusNode *right); //“关键字加入父结点”函数
void leaf_split(BPlusNode *old_node, BPlusTree *tree);                              //“仅叶子节点的节点分裂”函数
void bplus_insert(BPlusTree *tree, Book *book);                                     //“图书插入” 函数
BPlusNode* search_leaf(BPlusNode *node, int key);                                   //“查找节点” 函数
void add_book(int number, const char* name, const char* author, int total);         //“图书入库” 函数
void display_books();                                                               //“图书展示” 函数

/* 全局变量 */
BPlusTree library_tree = {NULL, NULL};

/* 核心函数实现 */

//“创建新节点”函数 
BPlusNode* create_node(bool is_leaf) {
    BPlusNode* node = calloc(1, sizeof(BPlusNode));
    //属性
    node->is_leaf = is_leaf;                        //是否是叶子节点
    node->keynum = 0;                               //关键字个数 状态
    node->parent = NULL;                            //父节点     状态
    return node;
}

//“关键字加入父结点”函数
void insert_to_parent(BPlusTree *tree, BPlusNode *left, int key, BPlusNode *right) {
    //需要传入的参数：B+树、左孩子节点、关键字、右孩子节点

    //提取 左孩子的父节点
    BPlusNode *parent = left->parent;  
     
    // 根节点分裂处理[10](@ref)
    if (!parent) {                                   //如果“左子树”的父节点不存在
        BPlusNode *new_root = create_node(false);   //创建左子树的新根节点
        new_root->keys[0] = key;                    //根节点的第一个关键字就是传进来的关键字key
        new_root->children[0] = left;               //根节点的第一个孩子是“左子树”
        new_root->children[1] = right;              //根节点的第二个孩子是“右子树”
        new_root->keynum = 1;                       //根节点的关键字个数更新为1
        left->parent = new_root;                    //“左子树”的父节点更新为新的“空节点”
        right->parent = new_root;                   //“右子树”的父节点更新为新的“空节点”
        tree->root = new_root;                      //整棵树的根节点 更新为新的“空节点”
        
        // 维护首叶指针[5](@ref)
        if (left->is_leaf) {                       //如果左子树是叶子节点
            tree->first_leaf = left;               //整颗 B+树的“首叶子节点” 是 “左子树/叶子节点”
            left->next = right;                    //“左叶子节点”的后继是“右子树/叶子节点”
            right->prev = left;                    //“右子树”的前驱是“左子树”
        }
        return;
    }

    // 非根节点插入[6](@ref)
    int pos = 0;                                             //初始化“插入位置”为0
    while (pos < parent->keynum && key > parent->keys[pos]){ //当“插入位置”小于关键字个数 且 关键字值大于当前关键字值时
        pos++;                                               //“插入位置”一直 从左往后 移动
                                                             //循环一直进行，直到找到插入位置
    }

    // 移动元素插入新键
    for (int i = parent->keynum; i > pos; i--) {     //判断条件：如果“父节点的关键字个数”>“插入位置”，进入循环，”父节点关键字个数-1“ 
        parent->keys[i] = parent->keys[i-1];         //父节点的“尾关键字”更新为 “尾关键字的前一个关键字”
        parent->children[i+1] = parent->children[i]; //父节点的“下一个孩子节点” 等于“上一个孩子节点”
    }
    parent->keys[pos] = key;
    parent->children[pos+1] = right;
    parent->keynum++;
        
    // 检查父节点分裂[9](@ref)
    if (parent->keynum > M) {
        BPlusNode* new_node = create_node(false);
        int split_pos = M/2;
        int promote_key = parent->keys[split_pos];
            
    // 数据迁移
    new_node->keynum = M - split_pos;
    for (int i=0; i<new_node->keynum; i++) {
        new_node->keys[i] = parent->keys[split_pos+1+i];
        new_node->children[i] = parent->children[split_pos+1+i];
        new_node->children[i]->parent = new_node;
    }
    new_node->children[new_node->keynum] = parent->children[split_pos+1+new_node->keynum];
            
    parent->keynum = split_pos;
    insert_to_parent(tree, parent, promote_key, new_node);
    }
}

//“仅叶子节点的分裂”函数
void leaf_split(BPlusNode *old_node, BPlusTree *tree) {
    BPlusNode* new_node = create_node(true);
    int split_pos = (M+1)/2; 

    // 数据迁移
    for(int i=split_pos; i<=M; i++) {
        new_node->books[i-split_pos] = old_node->books[i];
        new_node->keys[i-split_pos] = old_node->keys[i];
        old_node->books[i] = NULL;
    }
    new_node->keynum = M - split_pos + 1;
    old_node->keynum = split_pos;
    
    // 维护叶子链表[5](@ref)
    new_node->prev = old_node;
    new_node->next = old_node->next;
    if(old_node->next) old_node->next->prev = new_node;
    old_node->next = new_node;

    insert_to_parent(tree, old_node, new_node->keys[0], new_node);
}

//把 图书数据 插入 树结构（）函数   ———— （最底下一层）
void bplus_insert(BPlusTree *tree, Book *book) {
    int key = book->number;  //书号
    
    // 空树初始化[6](@ref)
    if (!tree->root) {
        tree->root = create_node(true);
        tree->first_leaf = tree->root;   //为什么要把第一个叶子节点和根节点分开？
    }
    
    // 查找插入位置   ————————  来了来了，我觉得这个插入位置是最难找的！！！！！
    BPlusNode *node = tree->root;    //重新找个节点放根节点
    while (!node->is_leaf) {      //如果节点是非叶子节点
        int i = 0;              //初始化位置参数为“0”
        while (i < node->keynum && key >= node->keys[i]) //如果位置参数小于关键字个数、且当前“书号”的值大于等于当前第i个关键字的值的话
            i++;    //直到找到 第一个大于当前“书号”的关键字的位置i  
        node = node->children[i];  //把位置i的关键字的值，
    }
    
    // 确定插入位置
    int pos = 0;
    while (pos < node->keynum && key > node->keys[pos]) 
        pos++;
    
    // 执行插入
    for (int i = node->keynum; i > pos; i--) {
        node->keys[i] = node->keys[i-1];
        node->books[i] = node->books[i-1];
    }
    node->keys[pos] = key;
    node->books[pos] = book;
    node->keynum++;
    
    // 检查叶子分裂[9](@ref)
    if (node->keynum > M) {
        leaf_split(node, tree);
    }
}

/* 业务逻辑函数 */
void add_book(int number, const char* name, const char* author, int total) {
    Book* new_book = malloc(sizeof(Book));
    new_book->number = number;
    strncpy(new_book->name, name, LENGTH);
    strncpy(new_book->author, author, LENGTH);
    new_book->total = total;
    new_book->current = total;
    bplus_insert(&library_tree, new_book);
}

BPlusNode* search_leaf(BPlusNode* node, int key) {
    if(!node) return NULL;
    while(!node->is_leaf) {
        int i=0;
        while(i < node->keynum && key >= node->keys[i]) i++;
        node = node->children[i];
    }
    return node;
}

void display_books() {
    BPlusNode* current = library_tree.first_leaf;
    printf("\n=== 图书列表 ===\n");
    while(current) {
        for(int i=0; i<current->keynum; i++) {
            Book* b = current->books[i];
            printf("书号:%d | 书名:%-20s | 作者:%-10s | 库存:%d/%d\n", 
                  b->number, b->name, b->author, b->current, b->total);
        }
        current = current->next;
    }
}

/* 测试主函数 */
int main() {
    add_book(1001, "C Programming", "K&R", 5);
    add_book(1002, "Algorithm", "CLRS", 3);
    display_books();
    return 0;
}
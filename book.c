#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define M 3        // B+树阶数
#define LENGTH 50  // 书名/作者最大长度
#define MAX_BORROW 10

/* 图书数据结构 */
typedef struct Book {
    int number;         // 书号（关键字）
    char name[LENGTH];  // 书名
    char author[LENGTH];// 著者
    int total;          // 总库存量
    int current;        // 现存量
} Book;

/* 借阅记录 */
typedef struct BorrowRecord {
    int card_id;        // 借书证号
    char due_date[11];  // 归还期限(YYYY-MM-DD)
} BorrowRecord;

// 叶子节点 类 
typedef struct BPlusLeaf {
    Book *book;                        // 书 本身的数据
    BorrowRecord records[MAX_BORROW];  // 借阅记录数组 ————我就不明白了，这玩意儿为啥非要设成是静态的呢？
    int record_count;                  // 当前借阅数量
    struct BPlusLeaf *next;            // 叶子节点 的 链表指针
} BPlusLeaf;

// 非叶子节点 类 
typedef struct BPlusNode {
    int is_leaf;        // 是否是叶子结点？   结点类型标识 ————为啥是整数类型的啊？
    int keynum;         // 关键字个数
    int keys[M+1];      // 关键字数组（书号）
    union {
        struct BPlusNode *children[M+2]; // 非叶子节点 的 指向其左右子树的指针【数组】。
        BPlusLeaf *leaf_children[M+2];   // 叶子节点指针
        //上面这段代码的意思是想说，要不然放左右子树的指针、要不然就放此非叶子结点下面紧接着的叶子结点的数据是吗？
    };
    struct BPlusNode *parent;   // 父节点指针
} BPlusTree;

/* 全局变量 */
BPlusTree *root = NULL;         // 根节点
BPlusLeaf *leaf_head = NULL;    // 叶子链表头指针

/* 初始化新 非叶子节点 函数 */
BPlusTree* new_internal_node() {
    BPlusTree *node = (BPlusTree*)malloc(sizeof(BPlusTree));  //新叶子节点
    memset(node, 0, sizeof(BPlusTree));   //——这是在干嘛？
    return node;
}

/* 初始化新 叶子节点 函数 */
BPlusLeaf* new_leaf_node(Book *book) {
    BPlusLeaf *leaf = (BPlusLeaf*)malloc(sizeof(BPlusLeaf));
    leaf->book = book;
    leaf->record_count = 0;
    leaf->next = NULL;
    return leaf;
}

/* 查找书号位置 */
//int keys[] —— 按升序排列的所有关键字。
//int keynum —— 关键字的数量。
//int target —— 目标书号

int find_key_index(int keys[], int keynum, int target) {
    int low = 0;              //左边界索引
    int high = keynum - 1;    //右边界索引

    // 4个关键字   索引：0、1、2、3.

    while (low <= high) {     
        int mid = (low + high) / 2;  //中间索引 向下取整
        //  首先 先找到中间索引  拿“目标书号target”和“中间索引mid”比大小
        if (keys[mid] == target) 
            return mid;
        else if (keys[mid] < target) 
            low = mid + 1;
        else 
            high = mid - 1;
    }
    return low; // 返回插入位置
}

/* 插入图书核心逻辑 */
void insert_book_core(BPlusTree** tree, Book *book) {
    if (*tree == NULL) {
        // 创建根节点
        BPlusTree *new_node = new_internal_node();
        new_node->is_leaf = 1; // 叶子节点
        new_node->keynum = 1;
        new_node->keys[0] = book->number;
        new_node->leaf_children[0] = new_leaf_node(book);
        *tree = new_node;
        return;
    }

    BPlusTree *current = *tree;
    BPlusTree *parent = NULL;
    int index;

    // 查找插入位置
    while (!current->is_leaf) {
        index = find_key_index(current->keys, current->keynum, book->number);
        parent = current;
        current = current->children[index];
    }

    // 插入到叶子节点
    index = find_key_index(current->keys, current->keynum, book->number);
    memmove(&current->keys[index + 1], &current->keys[index], (current->keynum - index) * sizeof(int));
    memmove(&current->leaf_children[index + 1], &current->leaf_children[index], (current->keynum - index) * sizeof(BPlusLeaf*));
    current->keys[index] = book->number;
    current->leaf_children[index] = new_leaf_node(book);
    current->keynum++;

    // 检查是否需要分裂
    if (current->keynum > M) {
        split_leaf_node(current, parent);
    }
}

/* 分裂叶子节点 */
void split_leaf_node(BPlusTree *node, BPlusTree *parent) {
    BPlusTree *new_node = new_internal_node();
    new_node->is_leaf = 1;
    new_node->keynum = M / 2;

    // 复制后半部分到新节点
    memmove(new_node->keys, &node->keys[M/2 + 1], (M/2) * sizeof(int));
    memmove(new_node->leaf_children, &node->leaf_children[M/2 + 1], (M/2) * sizeof(BPlusLeaf*));
    node->keynum = M / 2;

    // 更新父节点
    if (parent) {
        int index = find_key_index(parent->keys, parent->keynum, new_node->keys[0]);
        memmove(&parent->keys[index + 1], &parent->keys[index], (parent->keynum - index) * sizeof(int));
        memmove(&parent->children[index + 1], &parent->children[index], (parent->keynum - index + 1) * sizeof(BPlusTree*));
        parent->keys[index] = new_node->keys[0];
        parent->children[index + 1] = new_node;
        parent->keynum++;
    } else {
        // 创建新根节点
        BPlusTree *new_root = new_internal_node();
        new_root->is_leaf = 0;
        new_root->keynum = 1;
        new_root->keys[0] = new_node->keys[0];
        new_root->children[0] = node;
        new_root->children[1] = new_node;
        node->parent = new_root;
        new_node->parent = new_root;
        root = new_root;
    }
}

/* 查找叶子节点 */
BPlusLeaf* search_leaf(BPlusTree *tree, int number) {
    if (!tree) return NULL;

    BPlusTree *current = tree;
    while (!current->is_leaf) {
        int index = find_key_index(current->keys, current->keynum, number);
        current = current->children[index];
    }

    for (int i = 0; i < current->keynum; i++) {
        if (current->keys[i] == number) {
            return current->leaf_children[i];
        }
    }
    return NULL;
}

/* 删除节点核心逻辑 */
void delete_book_core(BPlusTree **tree, int number) {
    if (!*tree) return;

    BPlusTree *current = *tree;
    BPlusTree *parent = NULL;
    int index;

    // 查找删除位置
    while (!current->is_leaf) {
        index = find_key_index(current->keys, current->keynum, number);
        parent = current;
        current = current->children[index];
    }

    // 查找要删除的书
    for (int i = 0; i < current->keynum; i++) {
        if (current->keys[i] == number) {
            // 删除叶子节点中的书
            memmove(&current->keys[i], &current->keys[i + 1], (current->keynum - i - 1) * sizeof(int));
            memmove(&current->leaf_children[i], &current->leaf_children[i + 1], (current->keynum - i - 1) * sizeof(BPlusLeaf*));
            current->keynum--;

            // 检查是否需要合并
            if (current->keynum < M / 2 && current != *tree) {
                merge_or_rotate_nodes(current, parent, i);
            } else if (current == *tree && current->keynum == 0) {
                // 根节点为空，删除根节点
                free(*tree);
                *tree = NULL;
            }
            return;
        }
    }
}

/* 合并或旋转节点 */
void merge_or_rotate_nodes(BPlusTree *node, BPlusTree *parent, int index) {
    // 简化实现，实际需要更复杂的逻辑
    if (index > 0) {
        BPlusTree *prev_sibling = parent->children[index - 1];
        if (prev_sibling->keynum > M / 2) {
            // 从左兄弟借一个键
            memmove(&node->keys[1], node->keys, node->keynum * sizeof(int));
            memmove(&node->leaf_children[1], node->leaf_children, node->keynum * sizeof(BPlusLeaf*));
            node->keys[0] = prev_sibling->keys[prev_sibling->keynum - 1];
            node->leaf_children[0] = prev_sibling->leaf_children[prev_sibling->keynum - 1];
            node->keynum++;
            prev_sibling->keynum--;
            parent->keys[index - 1] = prev_sibling->keys[prev_sibling->keynum - 1];
        } else {
            // 合并左兄弟
            memmove(&node->keys[node->keynum], prev_sibling->keys, prev_sibling->keynum * sizeof(int));
            memmove(&node->leaf_children[node->keynum], prev_sibling->leaf_children, prev_sibling->keynum * sizeof(BPlusLeaf*));
            node->keynum += prev_sibling->keynum;
            memmove(&parent->keys[index - 1], &parent->keys[index], (parent->keynum - index) * sizeof(int));
            memmove(&parent->children[index], &parent->children[index + 1], (parent->keynum - index) * sizeof(BPlusTree*));
            parent->keynum--;
            free(prev_sibling);
        }
    } else if (index < parent->keynum) {
        BPlusTree *next_sibling = parent->children[index + 1];
        if (next_sibling->keynum > M / 2) {
            // 从右兄弟借一个键
            node->keys[node->keynum] = parent->keys[index];
            node->leaf_children[node->keynum] = next_sibling->leaf_children[0];
            node->keynum++;
            memmove(&next_sibling->keys[0], &next_sibling->keys[1], (next_sibling->keynum - 1) * sizeof(int));
            memmove(&next_sibling->leaf_children[0], &next_sibling->leaf_children[1], (next_sibling->keynum - 1) * sizeof(BPlusLeaf*));
            next_sibling->keynum--;
            parent->keys[index] = next_sibling->keys[0];
        } else {
            // 合并右兄弟
            node->keys[node->keynum] = parent->keys[index];
            node->leaf_children[node->keynum] = next_sibling->leaf_children[0];
            node->keynum++;
            memmove(&node->keys[node->keynum], next_sibling->keys, next_sibling->keynum * sizeof(int));
            memmove(&node->leaf_children[node->keynum], next_sibling->leaf_children, next_sibling->keynum * sizeof(BPlusLeaf*));
            node->keynum += next_sibling->keynum;
            memmove(&parent->keys[index], &parent->keys[index + 1], (parent->keynum - index - 1) * sizeof(int));
            memmove(&parent->children[index + 1], &parent->children[index + 2], (parent->keynum - index - 1) * sizeof(BPlusTree*));
            parent->keynum--;
            free(next_sibling);
        }
    }
}

/* 图书入库 */
void add_book(int number, const char *name, const char *author, int total) {
    BPlusLeaf *leaf = search_leaf(root, number);
    if (leaf != NULL) {
        // 已有图书，增加库存
        leaf->book->total += total;
        leaf->book->current += total;
        printf("图书已存在，库存增加。总库存: %d，现存量: %d\n", leaf->book->total, leaf->book->current);
        return;
    }
    
    Book *new_book = (Book*)malloc(sizeof(Book));
    new_book->number = number;
    strcpy(new_book->name, name);
    strcpy(new_book->author, author);
    new_book->total = total;
    new_book->current = total;
    
    insert_book_core(&root, new_book); // 插入B+树
    printf("图书添加成功。总库存: %d，现存量: %d\n", new_book->total, new_book->current);
}

/* 清除库存 */
void remove_book(int number) {
    BPlusLeaf *leaf = search_leaf(root, number);
    if (!leaf || leaf->book->number != number) {
        printf("书籍不存在，无法清除。\n");
        return;
    }
    
    delete_book_core(&root, number);
    free(leaf->book);
    free(leaf);
    printf("书籍已清除。\n");
}

/* 借阅操作 */
void borrow_book(int number, int card_id, const char *due_date) {
    BPlusLeaf *leaf = search_leaf(root, number);
    if (!leaf || leaf->book->current <= 0) {
        printf("无法借阅，库存不足或书籍不存在。\n");
        return;
    }

    if (leaf->record_count < MAX_BORROW) {
        BorrowRecord *r = &leaf->records[leaf->record_count++];
        r->card_id = card_id;
        strcpy(r->due_date, due_date);
        leaf->book->current--;
        printf("借阅成功，当前库存: %d\n", leaf->book->current);
    } else {
        printf("借阅记录已满，无法借阅。\n");
    }
}

/* 归还操作 */
void return_book(int number, int card_id) {
    BPlusLeaf *leaf = search_leaf(root, number);
    if (!leaf) {
        printf("书籍不存在。\n");
        return;
    }

    for (int i = 0; i < leaf->record_count; i++) {
        if (leaf->records[i].card_id == card_id) {
            // 移除借阅记录
            memmove(&leaf->records[i], &leaf->records[i + 1], 
                   (leaf->record_count - i - 1) * sizeof(BorrowRecord));
            leaf->record_count--;
            leaf->book->current++;
            printf("归还成功，当前库存: %d\n", leaf->book->current);
            break;
        }
    }
}

/* 显示树结构 */
void print_tree(BPlusTree *node, int level) {
    if (!node) return;
    
    printf("Level %d: ", level);
    for (int i = 0; i < node->keynum; i++) {
        printf("%d ", node->keys[i]);
    }
    printf("\n");
    
    if (!node->is_leaf) {
        for (int i = 0; i <= node->keynum; i++) {
            print_tree(node->children[i], level + 1);
        }
    } else {
        BPlusLeaf *leaf = node->leaf_children[0];
        while (leaf) {
            printf("Leaf[%d]: %s (Total:%d Current:%d)\n",
                  leaf->book->number, leaf->book->name, 
                  leaf->book->total, leaf->book->current);
            leaf = leaf->next;
        }
    }
}

/* 保存到文件 */
void save_to_file(const char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        printf("无法打开文件。\n");
        return;
    }

    // 保存根节点
    fwrite(&root, sizeof(BPlusTree*), 1, file);

    // 层次遍历保存节点
    if (root) {
        BPlusTree *queue[100];
        int front = 0, rear = 0;
        queue[rear++] = root;

        while (front < rear) {
            BPlusTree *node = queue[front++];
            fwrite(node, sizeof(BPlusTree), 1, file);

            if (!node->is_leaf) {
                for (int i = 0; i <= node->keynum; i++) {
                    if (node->children[i]) {
                        queue[rear++] = node->children[i];
                    }
                }
            }
        }
    }

    fclose(file);
    printf("数据已保存到文件。\n");
}

/* 从文件加载 */
void load_from_file(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("无法打开文件。\n");
        return;
    }

    // 读取根节点
    fread(&root, sizeof(BPlusTree*), 1, file);

    // 重建树结构
    if (root) {
        BPlusTree *nodes[100];
        int count = 0;
        nodes[count++] = root;

        while (count > 0) {
            BPlusTree *node = nodes[--count];
            fread(node, sizeof(BPlusTree), 1, file);

            if (!node->is_leaf) {
                for (int i = 0; i <= node->keynum; i++) {
                    if (node->children[i]) {
                        nodes[count++] = node->children[i];
                    }
                }
            }
        }
    }

    fclose(file);
    printf("数据已从文件加载。\n");
}

int main() {
    int choice, number, card_id;
    char name[LENGTH], author[LENGTH], due_date[11];

    while (1) {
        printf("\n图书管理系统\n");
        printf("1. 采编入库\n");
        printf("2. 清除库存\n");
        printf("3. 借阅\n");
        printf("4. 归还\n");
        printf("5. 显示树结构\n");
        printf("6. 保存到文件\n");
        printf("7. 从文件加载\n");
        printf("8. 退出\n");
        printf("请选择操作: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                printf("输入书号: ");
                scanf("%d", &number);
                printf("输入书名: ");
                scanf("%s", name);
                printf("输入作者: ");
                scanf("%s", author);
                printf("输入总库存量: ");
                int total;
                scanf("%d", &total);
                add_book(number, name, author, total);
                break;
            case 2:
                printf("输入要清除的书号: ");
                scanf("%d", &number);
                remove_book(number);
                break;
            case 3:
                printf("输入书号: ");
                scanf("%d", &number);
                printf("输入借书证号: ");
                scanf("%d", &card_id);
                printf("输入归还期限(YYYY-MM-DD): ");
                scanf("%s", due_date);
                borrow_book(number, card_id, due_date);
                break;
            case 4:
                printf("输入书号: ");
                scanf("%d", &number);
                printf("输入借书证号: ");
                scanf("%d", &card_id);
                return_book(number, card_id);
                break;
            case 5:
                print_tree(root, 0);
                break;
            case 6:
                save_to_file("library.dat");
                break;
            case 7:
                load_from_file("library.dat");
                break;
            case 8:
                return 0;
            default:
                printf("无效选择。\n");
        }
    }

    return 0;
}
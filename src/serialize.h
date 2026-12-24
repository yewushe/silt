#ifndef SERIALIZE_H
#define SERIALIZE_H

typedef struct ObjFunction ObjFunction;

bool writeSltcFile(const char* path, ObjFunction* function);
ObjFunction* readSltcFile(const char* path);

#endif // SERIALIZE_H

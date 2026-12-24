/**
 * @file list.h
 * Intrusive double-linked list implementation,
 * based on https://github.com/webcoyote/coho/blob/master/Base/List.h
 */

#include "../3rdParty/Storm/Source/storm.h"

#if defined(_MSC_VER) && _MSC_VER < 1100
// VC4.2 has no bool
typedef int bool;
#endif

#define OBJECT_NAME(obj) (((const char *)&typeid(obj)) + 8)

/******************************************************************************
 *
 *   List definition macros
 *
 ***/

/** Define a field within a structure that will be used to link it into a list */
#define LIST_LINK(T) TLink<T>

template <class T>
class TLink;

/******************************************************************************
 *
 *   TList
 *
 ***/

//=============================================================================
template <class T>
class TList {
public:
	TList()
	{
		// Mark this node as the end of the list, with the link offset set
		m_offset = offsetof(T, m_Link);
		m_link.m_prevLink = &m_link;
		m_link.m_nextNode = (T *)~((size_t)&m_link - offsetof(T, m_Link));
	}
	~TList()
	{
		// BUGFIX: Unlinking does not free memory, should use DeleteAll()
		UnlinkAll();
	}

	void DeleteAll()
	{
		T *node;
		while ((node = m_link.Next()) != NULL) {
#if !defined(HELLFIRE) && VERSION < 108
			delete node;
#else
			node->Delete(0x0);
			SDelete(node);
#endif
		}
	}

	T *Head()
	{
		return m_link.Next();
	}

	enum InsertPos {
		NONE = 0,
		AFTER,
		BEFORE
	};

	void Insert(T *node, InsertPos pos, T *ref)
	{
		TLink<T> *reflink;
#if !defined(HELLFIRE) && VERSION < 108
		TLink<T> *i = GetLinkFromNode(node);
#else
		TLink<T> *i = node ? GetLinkFromNode(node) : &m_link;
#endif
		if (i->IsLinked())
			i->Unlink();

		reflink = ref ? GetLinkFromNode(ref) : &m_link;

		switch (pos) {
		case AFTER:
			i->m_prevLink = reflink;
			i->m_nextNode = reflink->m_nextNode;
			reflink->NextLink(m_offset)->m_prevLink = i;
			reflink->m_nextNode = node;
			break;
		case BEFORE:
			i->InsertBefore(node, reflink);
			break;
		}
	}
	void UnlinkAll()
	{
		for (;;) {
			T *node = m_link.Next();
			if (node == NULL)
				break;
			node->m_Link.Unlink();
		}
	}
	T *Remove(T *node)
	{
#if !defined(HELLFIRE) && VERSION < 108
		T *next = node->m_Link.Next();
		delete node;
#else
		TLink<T> *link = node ? &node->m_Link : &m_link;
		T *next = link->Next();
		node->Delete(0x0);
		SDelete(node);
#endif
		return next;
	}
	T *Create(InsertPos pos = BEFORE, size_t extra = 0, int memflags = 0)
	{
		T *node = new (extra, memflags) T;
		if (pos != NONE)
			Insert(node, pos, NULL);
		return node;
	}

private:
	size_t m_offset;
	TLink<T> m_link;

	TLink<T> *GetLinkFromNode(T *node) const
	{
		//    assert(m_offset != (size_t) -1);
		//    return (TLink<T> *) ((size_t) node + m_offset);
		return &node->m_Link;
	}

	// Hide copy-constructor and assignment operator
	TList(const TList &);
	TList &operator=(const TList &);

	static __forceinline void SDelete(T *node)
	{
		SMemFree(node, (char *)OBJECT_NAME(T), SLOG_OBJECT, 0);
	}
};










/******************************************************************************
 *
 *   TLink
 *
 ***/

//=============================================================================
template <class T>
class TLink {
public:
	TLink()
	    : m_prevLink(NULL)
	    , m_nextNode(NULL)
	{
	}
	~TLink()
	{
		Unlink();
	}

#if !defined(HELLFIRE) && VERSION < 108
	BOOL IsLinked() const
#else
	bool IsLinked() const
#endif
	{
		return m_prevLink != NULL;
	}
	void Unlink();

	T *Next()
	{
#if !defined(HELLFIRE) && VERSION < 109
		if ((ptrdiff_t)m_nextNode > 0)
			return m_nextNode;
		return NULL;
#else
		if ((ptrdiff_t)m_nextNode <= 0)
			return NULL;
		return m_nextNode;
#endif
	}

	TLink<T> *NextLink(size_t offset = -1)
	{
#if !defined(HELLFIRE) && VERSION < 109
		if ((ptrdiff_t)m_nextNode < 0)
#else
		if ((ptrdiff_t)m_nextNode <= 0)
#endif
			return (TLink<T> *)~((size_t)m_nextNode);

#if VERSION >= 107
		if ((int)offset < 0) {
			// Calculate the offset from a node pointer to a link structure
			offset = (size_t)this - (size_t)m_prevLink->m_nextNode;
		}

		// Get the link field for the next node
		return (TLink<T> *)((size_t)m_nextNode + offset);
#else
		// Get the link field for the next node, a negative offset is calculated from a node pointer to a link structure
		return (TLink<T> *)((size_t)m_nextNode + ((int)offset < 0 ? (size_t)this - (size_t)m_prevLink->m_nextNode : offset));
#endif
	}

	void InsertBefore(T *node, TLink<T> *nextLink)
	{
		TLink<T> *p = nextLink->m_prevLink;
		m_prevLink = p;
		m_nextNode = p->m_nextNode;

		p->m_nextNode = node;
		nextLink->m_prevLink = this;
	}

	__forceinline void InsertAfter(T *node, TLink<T> *prevLink, const size_t &offset)
	{
		m_prevLink = prevLink;
		m_nextNode = prevLink->m_nextNode;

		prevLink->NextLink(offset)->m_prevLink = this;
		prevLink->m_nextNode = node;
	}

private:
	TLink<T> *m_prevLink; // pointer to the previous >link field<
	T *m_nextNode;        // pointer to the next >object<

	// Hide copy-constructor and assignment operator
	TLink(const TLink &);
	TLink &operator=(const TLink &);

	friend class TList<T>;
};

//=============================================================================
template <class T>
void TLink<T>::Unlink()
{
	if (IsLinked()) {
		NextLink()->m_prevLink = m_prevLink;
		m_prevLink->m_nextNode = m_nextNode;

		m_prevLink = NULL;
		m_nextNode = NULL;
	}
}

/*
 *  CThread.cpp
 *  oxeye
 *
 *  Created by aegzorz on 2007-02-09.
 *  Copyright 2007 Mojang AB. All rights reserved.
 *
 */

#include "CThread.h"

CThread::CThread( pthread_fn threadFunc, void* threadParam )
{
#ifdef _WIN32
	mp_threadFunc = (LPTHREAD_START_ROUTINE) threadFunc;

	m_threadHandle = CreateThread(
		NULL,				// pointer to security attributes
		NULL,               // initial thread stack size
		mp_threadFunc,		// pointer to thread function
		threadParam,        // argument for new thread
		NULL,               // creation flags
		&m_threadID        // pointer to receive thread ID
	);
#else
	mp_threadFunc = (pthread_fn)threadFunc;

	pthread_attr_init(&m_attributes);
#ifndef ANDROID
	pthread_attr_setdetachstate( &m_attributes, PTHREAD_CREATE_DETACHED );
#endif
	/*int error =*/ pthread_create(&m_thread, &m_attributes, mp_threadFunc,threadParam);
#endif
}

void CThread::sleep(const unsigned int millis) {
#ifdef _WIN32
	Sleep(millis);
#else
	usleep(millis * 1000);
#endif
}

CThread::~CThread() {
#ifdef _WIN32
	TerminateThread(m_threadHandle, 0);
#else
	pthread_join(m_thread, NULL);
	pthread_attr_destroy(&m_attributes);
#endif
}
